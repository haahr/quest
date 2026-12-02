"""Unit files' paths: finding the files of interfaces (<name>.int.quest, or a
fresh .qi), modules (<name>.mod.quest), and objects (<name>.o) on the search
path (the importing unit's directory, then -I, QUEST_LIB, and lib/;
docs/modules.md §2.2), and the canonical names of units, their paths relative
to the search roots (§2.3), whose components must be letters and digits.

It also reads what is recorded in a .qi (its dependencies, to decide whether
it is stale) and tells which options compile C (is_c_compilation_mode).

The self-hosted counterpart is questlang/modules/paths.
"""

from __future__ import annotations

import json
import os
import re
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Optional, Union

from quest.config.abi import built_from, has_current_abi
from quest.config import CompilerOptions
from quest.common.diagnostics import QuestCompilerError, QuestTypeError
from quest.common.location import read_source
from quest.syntax.tokens import TokenKind
from quest.syntax.tokenizer import Tokenizer

DEFAULT_PROJECT_DIR = Path(__file__).resolve().parents[4]
DEFAULT_LIB_DIR = (DEFAULT_PROJECT_DIR / "lib").resolve()

UNIT_SUFFIXES = (".int.quest", ".mod.quest", ".qi", ".o")

# Each directory and file name in a canonical name; anything else could not be
# mangled into C identifiers unambiguously (docs/modules.md §2.3,
# docs/name-mangling.md §4.1).
_NAME_COMPONENT = re.compile(r"[A-Za-z0-9]+")


@dataclass(frozen=True)
class InterfaceDependency:
    """An interface that an interface imports, directly or through the
    interfaces it imports.

    path is the interface path as written in the importing interface, dir the
    importing interface's directory (the path was resolved from it, by sibling
    search, before the include paths), and source the .int.quest it resolved to,
    or "" if none (a builtin or prebuilt interface). A .qi records the
    dependencies of its interface, so that it is stale when one of them changes
    or would resolve elsewhere (docs/build-process.md §5, Rule 1).
    """
    path: str
    dir: str
    source: str


def same_source(found: Optional[Path], recorded: str) -> bool:
    """True if found, a resolved source or None, is the file recorded ("" for
    none)."""
    if found is None or not recorded:
        return found is None and not recorded
    return found.resolve() == Path(recorded).resolve()


def recorded_dependencies(qi_path: Path) -> Optional[list[InterfaceDependency]]:
    """The interface dependencies a .qi records, or None if it cannot be read or
    records none."""
    try:
        data = json.loads(Path(qi_path).read_text(encoding="utf-8"))
        deps = data["value"]["deps"]
        return [InterfaceDependency(path=d["path"], dir=d["dir"], source=d["source"]) for d in deps]
    except (OSError, ValueError, KeyError, TypeError):
        return None


def dependency_change(
    deps: list[InterfaceDependency], include_paths: list[Path], artifact_mtime: float, resolver: Any = None
) -> Optional[str]:
    """Says how an interface's recorded dependencies changed since an artifact
    built from them, or returns None.

    A dependency changed if its path would now resolve to a different source
    (from the directory recorded with it, then include_paths), or if its source
    is newer than the artifact. resolver (a quest.modules.resolution.Resolver),
    if given, resolves the paths, so that each is resolved once in a
    compilation.
    """
    for dep in deps:
        from_dir = Path(dep.dir) if dep.dir else None
        if resolver is not None:
            src = resolver.interface_source(dep.path, from_dir, include_paths)
        else:
            src = resolve_interface_source_file(dep.path, from_dir, include_paths)
        if not same_source(src, dep.source):
            return f"interface '{dep.path}' now resolves to {src or 'no source'}, not {dep.source or 'no source'}"
        if src is not None and src.stat().st_mtime > artifact_mtime:
            return f"imported interface {src} is newer"
    return None


def _dependencies_unchanged(qi_path: Path, include_paths: list[Path]) -> bool:
    """True if a .qi records its interface's dependencies and none has changed
    since it was built."""
    deps = recorded_dependencies(qi_path)
    return deps is not None and dependency_change(deps, include_paths, qi_path.stat().st_mtime) is None


def strip_unit_suffix(filename: str) -> str:
    """Strips recognized unit suffixes (.int.quest, .mod.quest, .qi, .o) from a
    filename."""
    for ext in UNIT_SUFFIXES:
        if filename.endswith(ext):
            return filename[: -len(ext)]
    return filename


def _declared_name(file_path: Optional[Path], fallback: str, keyword: TokenKind) -> str:
    """Returns the name after the first keyword token in file_path, else
    fallback."""
    if file_path is None or not file_path.is_file():
        return fallback
    try:
        tokens = Tokenizer(read_source(file_path), str(file_path)).tokenize_all()
    except (OSError, QuestCompilerError):
        return fallback
    for tok, nxt in zip(tokens, tokens[1:]):
        if tok.kind == keyword:
            return nxt.lexeme
    return fallback


def declared_module_name(file_path: Optional[Path], canon_name: str) -> str:
    """Returns the name declared by `module <name>` in file_path, else the last
    segment of canon_name."""
    return _declared_name(file_path, canon_name.split("/")[-1], TokenKind.KW_MODULE)


def declared_interface_name(file_path: Optional[Path], name: str) -> str:
    """Returns the name declared by `interface <name>` in file_path, else the
    last segment of name."""
    return _declared_name(file_path, name.split("/")[-1], TokenKind.KW_INTERFACE)


def is_c_compilation_mode(target: Optional[Union[CompilerOptions, Any]] = None) -> bool:
    """Checks whether the compiler options or environment specify actively
    compiling C code."""
    if target is None:
        return False
    if isinstance(target, CompilerOptions):
        return target.is_c_compilation_mode
    opts = target.options
    if isinstance(opts, CompilerOptions):
        return opts.is_c_compilation_mode
    return False


def is_typecheck_only(target: Optional[Union[CompilerOptions, Any]] = None) -> bool:
    """Checks whether compiler options specify stopping after typechecking in
    non-C mode."""
    if target is None:
        return False
    if isinstance(target, CompilerOptions):
        return target.is_typecheck_only
    opts = target.options
    if isinstance(opts, CompilerOptions):
        return opts.is_typecheck_only
    return False


def resolve_interface_file(
    name: str,
    current_dir: Optional[Path],
    include_paths: list[Path],
) -> Optional[Path]:
    """Finds interface `name` on the search path: a fresh .qi if there is one,
    else its .int.quest.

    A .qi is fresh when it records this compiler's ABI version and the source it
    was built from, and is at least as new as that source (docs/build-process.md
    §5.2). Without a source, the first .qi found is returned whatever its ABI
    version; loading it reports an incompatible one.
    """
    source_file = resolve_interface_source_file(name, current_dir, include_paths)
    source_mtime = source_file.stat().st_mtime if source_file is not None else None

    stem = name.lower()
    dirs_to_check: list[Path] = []
    if current_dir is not None:
        dirs_to_check.append(current_dir)
    for inc in include_paths:
        dirs_to_check.append(Path(inc))
    env_lib = os.environ.get("QUEST_LIB")
    if env_lib:
        dirs_to_check.append(Path(env_lib))
    if DEFAULT_LIB_DIR.is_dir():
        dirs_to_check.append(DEFAULT_LIB_DIR)
    if DEFAULT_PROJECT_DIR.is_dir():
        dirs_to_check.append(DEFAULT_PROJECT_DIR)

    for d in dirs_to_check:
        qi_candidate = d / f"{stem}.qi"
        if not qi_candidate.is_file():
            continue
        if source_mtime is None:
            return qi_candidate.resolve()
        if (
            has_current_abi(qi_candidate)
            and qi_candidate.stat().st_mtime >= source_mtime
            and built_from(qi_candidate, source_file)
            and _dependencies_unchanged(qi_candidate, include_paths)
        ):
            return qi_candidate.resolve()

    return source_file


def resolve_interface_source_file(
    name: str,
    current_dir: Optional[Path],
    include_paths: list[Path],
) -> Optional[Path]:
    """Finds <name.lower()>.int.quest in current_dir, include_paths, or
    DEFAULT_LIB_DIR."""
    filename = f"{name.lower()}.int.quest"
    if current_dir is not None:
        candidate = current_dir / filename
        if candidate.is_file():
            return candidate.resolve()

    for inc in include_paths:
        candidate = Path(inc) / filename
        if candidate.is_file():
            return candidate.resolve()

    env_lib = os.environ.get("QUEST_LIB")
    if env_lib:
        candidate = Path(env_lib) / filename
        if candidate.is_file():
            return candidate.resolve()

    if DEFAULT_LIB_DIR.is_dir():
        candidate = DEFAULT_LIB_DIR / filename
        if candidate.is_file():
            return candidate.resolve()

    if DEFAULT_PROJECT_DIR.is_dir():
        candidate = DEFAULT_PROJECT_DIR / filename
        if candidate.is_file():
            return candidate.resolve()

    return None


def resolve_module_file(
    name: str,
    current_dir: Optional[Path],
    include_paths: list[Path],
) -> Optional[Path]:
    """Finds <name.lower()>.mod.quest in current_dir, include_paths, or
    DEFAULT_LIB_DIR."""
    filename = f"{name.lower()}.mod.quest"
    if current_dir is not None:
        candidate = current_dir / filename
        if candidate.is_file():
            return candidate.resolve()

    for inc in include_paths:
        candidate = Path(inc) / filename
        if candidate.is_file():
            return candidate.resolve()

    env_lib = os.environ.get("QUEST_LIB")
    if env_lib:
        candidate = Path(env_lib) / filename
        if candidate.is_file():
            return candidate.resolve()

    if DEFAULT_LIB_DIR.is_dir():
        candidate = DEFAULT_LIB_DIR / filename
        if candidate.is_file():
            return candidate.resolve()

    if DEFAULT_PROJECT_DIR.is_dir():
        candidate = DEFAULT_PROJECT_DIR / filename
        if candidate.is_file():
            return candidate.resolve()

    return None


def resolve_object_file(
    name: str,
    current_dir: Optional[Path],
    include_paths: list[Path],
) -> Optional[Path]:
    """Finds <name.lower()>.o in current_dir, include_paths, or
    DEFAULT_LIB_DIR."""
    filename = f"{name.lower()}.o"
    if current_dir is not None:
        candidate = current_dir / filename
        if candidate.is_file():
            return candidate.resolve()

    for inc in include_paths:
        candidate = Path(inc) / filename
        if candidate.is_file():
            return candidate.resolve()

    env_lib = os.environ.get("QUEST_LIB")
    if env_lib:
        candidate = Path(env_lib) / filename
        if candidate.is_file():
            return candidate.resolve()

    if DEFAULT_LIB_DIR.is_dir():
        candidate = DEFAULT_LIB_DIR / filename
        if candidate.is_file():
            return candidate.resolve()

    if DEFAULT_PROJECT_DIR.is_dir():
        candidate = DEFAULT_PROJECT_DIR / filename
        if candidate.is_file():
            return candidate.resolve()

    return None


def canonical_roots(include_paths: list[Path], program_dir: Optional[Path] = None) -> list[Path]:
    """Returns the directories canonical names are relative to, in the order
    canonicalize_module_path tries them.

    The include roots (QUEST_LIB, include paths, lib/, the project directory)
    come first, deepest first, then the program's directory, which names only
    the units under none of the include roots.
    """
    roots: list[Path] = []
    env_lib = os.environ.get("QUEST_LIB")
    if env_lib:
        roots.append(Path(env_lib).resolve())
    for inc in include_paths:
        roots.append(Path(inc).resolve())
    if DEFAULT_LIB_DIR.is_dir():
        roots.append(DEFAULT_LIB_DIR.resolve())
    if DEFAULT_PROJECT_DIR.is_dir():
        roots.append(DEFAULT_PROJECT_DIR.resolve())
    roots.sort(key=lambda p: len(p.parts), reverse=True)
    if program_dir is not None:
        roots.append(Path(program_dir).resolve())
    return list(dict.fromkeys(roots))


def canonicalize_module_path(
    file_path: Path,
    include_paths: list[Path],
    program_dir: Optional[Path] = None,
) -> str:
    """Computes the canonical hierarchical name of the unit in file_path (e.g.
    'util/path').

    The name is the file's path, without its suffix, relative to the first of
    canonical_roots that contains it (docs/modules.md §2.3); a file under none
    of them is named by its base name. It depends only on the file and the
    roots, not on the import that found it, so importers, the unit itself,
    manifests, and mangled C symbols all agree on it as long as they pass the
    same include paths and program directory.

    Raises QuestTypeError if a directory or file name in it contains anything
    but ASCII letters and digits.
    """
    resolved = file_path.resolve()
    parts = [resolved.name]
    for root in canonical_roots(include_paths, program_dir):
        try:
            parts = list(resolved.relative_to(root).parts)
        except ValueError:
            continue
        break
    parts[-1] = strip_unit_suffix(parts[-1])
    bad = [part for part in parts if not _NAME_COMPONENT.fullmatch(part)]
    if bad:
        raise QuestTypeError(
            f"Invalid module path '{'/'.join(parts)}' for '{resolved}': '{bad[0]}' contains characters other than "
            f"letters and digits, which are the only ones allowed in the directory and file names of interfaces "
            f"and modules"
        )
    return "/".join(parts)


def find_canonical_module_source(
    canon_name: str,
    include_paths: list[Path],
    program_dir: Optional[Path] = None,
) -> Optional[Path]:
    """Finds the module source whose canonical name is canon_name, the inverse
    of canonicalize_module_path."""
    relative = f"{canon_name.lower()}.mod.quest"
    for root in canonical_roots(include_paths, program_dir):
        candidate = root / relative
        if candidate.is_file() and canonicalize_module_path(candidate, include_paths, program_dir) == canon_name:
            return candidate.resolve()
    return None


def canonicalize_interface_name(
    file_path: Optional[Path],
    include_paths: list[Path],
    declared_name: str,
    program_dir: Optional[Path] = None,
) -> str:
    """Computes canonical hierarchical interface name (e.g. 'util/Path')."""
    if file_path is None:
        return declared_name
    canon_mod = canonicalize_module_path(file_path, include_paths, program_dir)
    base_name = declared_name.split("/")[-1]
    if "/" in canon_mod:
        parent_dir = str(Path(canon_mod).parent)
        return f"{parent_dir}/{base_name}"
    if "/" in declared_name:
        return declared_name
    return base_name


def canonicalize_module_name(
    file_path: Optional[Path],
    include_paths: list[Path],
    raw_name: str,
    program_dir: Optional[Path] = None,
) -> str:
    """Computes canonical hierarchical module name (e.g. 'util/path')."""
    if file_path is None:
        return raw_name
    return canonicalize_module_path(file_path, include_paths, program_dir)

