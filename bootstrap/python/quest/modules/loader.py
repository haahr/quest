"""The loader of interfaces and modules from their files, for the compilers
and the type checker, sharing each loaded unit among its importers by
canonical name. (The interpreter evaluates the modules it loads,
load_module_for_interpreter in quest.interpreter.treewalk.)

- Resolves interface files as <name.lower()>.int.quest or <name.lower()>.qi
- Resolves module files as <name.lower()>.mod.quest
- Search order: current file directory first, then include paths (-I)
- Verifies single top-level interface/module declaration matching filename
- Enforces interface conformance and case normalization
- Prevents cyclic dependencies with cycle detection

The self-hosted counterpart is questlang/modules/loader.
"""

from __future__ import annotations

import os
from pathlib import Path
from typing import TYPE_CHECKING, Optional

import quest.syntax.ast as ast
from quest.common.diagnostics import QuestTypeError
from quest.modules.elaboration import (
    create_module_export_scope,
    elaborate_interface,
    extract_module_external_types,
    elaborate_module,
    register_unit_loader,
)
from quest.modules.resolution import Resolved, fresh_interface_qi, resolve_interface, resolve_module
from quest.modules.units import UnitKind
from quest.modules.artifacts.placement import has_fresh_module_artifacts
from quest.modules.artifacts.interface_compiler import (
    ensure_resolved_interface_artifacts,
    load_interface_from_qi_file,
)
from quest.modules.paths import (
    DEFAULT_LIB_DIR,
    DEFAULT_PROJECT_DIR,
    declared_interface_name,
    declared_module_name,
    is_c_compilation_mode,
    is_typecheck_only,
    resolve_object_file,
)
from quest.common.location import SourceMap, display_file_name, read_source
from quest.modules.units import parse_unit

if TYPE_CHECKING:
    from quest.types.env import Environment, Scope
    from quest.typechecker.typed_ast import TypedModule


def interface_artifact_root(name: str, env: Environment) -> Optional[Path]:
    """The directory under which interface `name`, imported from
    env.current_dir, has its artifacts when env loads it from its .qi
    (load_interface): the build directory, or in a standalone C compilation (no
    build directory), the search root of its source. None when env elaborates
    interfaces from source."""
    return resolved_artifact_root(env, resolve_interface(name, env))


def _searched_dirs(env: Environment) -> list[str]:
    """The directories searched for a unit's source, in order, as a "cannot
    find" error lists them: the importing unit's, the include paths (but the
    build directory), $QUEST_LIB, lib/, and the project directory, as the
    self-hosted paths.searchedDirs lists them."""
    searched = [str(env.current_dir)] if env.current_dir else []
    searched.extend(_listed_include_paths(env))
    env_lib = os.environ.get("QUEST_LIB")
    if env_lib:
        searched.append(env_lib)
    if DEFAULT_LIB_DIR.is_dir():
        searched.append(str(DEFAULT_LIB_DIR))
    if DEFAULT_PROJECT_DIR.is_dir():
        searched.append(str(DEFAULT_PROJECT_DIR))
    return searched


def _listed_include_paths(env: Environment) -> list[str]:
    """The include paths an error lists as searched for a unit's source: all
    but the build directory, which holds only artifacts."""
    build_dir = env.options.build_dir if env.options is not None else None
    built = str(Path(build_dir).resolve()) if build_dir is not None else None
    return [str(p) for p in env.include_paths if built is None or str(Path(p).resolve()) != built]


def resolved_artifact_root(env: Environment, resolved: Resolved) -> Optional[Path]:
    """interface_artifact_root, given the interface's resolution."""
    build_dir = env.options.build_dir if env.options is not None else None
    if build_dir is not None:
        return Path(build_dir).resolve()
    if not is_c_compilation_mode(env):
        return None
    if resolved.source is not None:
        # Standalone compilation: artifacts go next to the source, under the
        # search root that gives it its canonical name (adding the source's own
        # directory as a root would change that name).
        return resolved.source.parents[len(Path(resolved.canonical_name).parts) - 1].resolve()
    if resolved.prebuilt is not None and "/" in resolved.path:
        rel_parts = len(Path(resolved.path.lower()).parts)
        return resolved.prebuilt.parents[rel_parts - 1].resolve()
    return (env.current_dir or Path.cwd()).resolve()


def load_interface(name: str, env: Environment) -> Scope:
    """Loads, validates, and elaborates interface `name`, as imported from
    env.current_dir.

    An interface with a file is the one in that file: interfaces loaded from
    files (or builtins with sources in lib/) are shared by all importers, as
    units of env.units keyed by canonical name (docs/modules.md §2.3). Only an
    interface without a file (a builtin, or one declared in the program) is
    found by the name registered for it. The name is registered for the
    importer.
    """
    norm_name = name.lower()
    resolved = resolve_interface(name, env)
    int_src = resolved.source
    unit_file = resolved.unit_file
    canon_name = resolved.canonical_name

    # Files are found whatever the case of their names, but an interface's name
    # is its declared name, so an import of util/maybe, a module's name, finds
    # maybe.int.quest's interface Maybe and is refused, here before any loaded
    # copy is reused. A name that differs in more than case is the file's
    # mistake, reported where its source is elaborated.
    if int_src is not None:
        declared = declared_interface_name(int_src, name)
        last = name.split("/")[-1]
        if declared != last and declared.lower() == last.lower():
            raise QuestTypeError(
                f"Undefined interface '{name}': '{int_src.name}' declares interface '{declared}' "
                f"(interface names are case-sensitive)"
            )

    def _register(scope: Scope) -> Scope:
        env.register_interface(name, scope)
        decl_name = name.split("/")[-1]
        if decl_name != name:
            env.register_interface(decl_name, scope)
        if canon_name != name:
            env.register_interface(canon_name, scope)
        if unit_file is not None:
            env.units.unit(UnitKind.INTERFACE, canon_name).scope = scope
        return scope

    if unit_file is None:
        existing = env.lookup_interface(name)
        if existing is not None:
            return existing
    else:
        loaded = env.units.interface_scope(canon_name)
        if loaded is not None:
            return _register(loaded)

    # Cycle detection
    if canon_name in env._loading_interfaces:
        chain = env._loading_interfaces + [canon_name]
        raise QuestTypeError(
            f"Cyclic dependency detected in interface imports: {' -> '.join(chain)}"
        )

    def _load_qi(qi_file: Path) -> Scope:
        # The .qi records the interface's imports as written in its source, so
        # they are resolved from there.
        saved_dir = env.current_dir
        env.current_dir = int_src.parent if int_src is not None else qi_file.parent
        env._loading_interfaces.append(canon_name)
        try:
            with env.unit_names():
                return load_interface_from_qi_file(qi_file, env)
        finally:
            env._loading_interfaces.pop()
            env.current_dir = saved_dir

    # With a build directory (every driver run) or in C compilation mode, the
    # interface is loaded from its .qi, which is rebuilt first if stale
    # (docs/build-process.md §5).
    out_root = resolved_artifact_root(env, resolved)
    if out_root is not None:
        qi_file = ensure_resolved_interface_artifacts(resolved, out_root, resolver=env.units.resolver).qi_file

        if qi_file and qi_file.is_file():
            if out_root not in env.include_paths:
                env.include_paths.insert(0, out_root)
            return _register(_load_qi(qi_file))

    # A fresh .qi on the search path (from a standalone compilation), else the
    # source
    file_path = fresh_interface_qi(resolved)
    if file_path is None:
        searched = _searched_dirs(env)
        raise QuestTypeError(
            f"Undefined interface '{name}': cannot find interface file for '{name}' "
            f"(looked for '{norm_name}.qi' or '{norm_name}.int.quest' in {searched})"
        )

    if file_path.suffix == ".qi":
        return _register(_load_qi(file_path))

    try:
        source_text = read_source(file_path)
    except OSError as err:
        raise QuestTypeError(f"Error reading interface file '{file_path}': {err}")

    source_map = SourceMap(source_text, display_file_name(file_path))
    with env.unit_source(source_map):
        prog = parse_unit(source_text, file_path, source_map)

        if not isinstance(prog, ast.Program):
            raise QuestTypeError(f"Malformed parse result in '{file_path}'")

        if len(prog.phrases) != 1:
            raise QuestTypeError(
                f"Interface file '{file_path.name}' must contain only a single interface declaration, "
                f"but found {len(prog.phrases)} phrases"
            )

        decl = prog.phrases[0]
        if not isinstance(decl, ast.InterfaceDecl):
            raise QuestTypeError(
                f"Expected interface declaration in '{file_path.name}', but found {type(decl).__name__}"
            )

        expected_base = file_path.name.split(".")[0].lower()
        if decl.name.lower() != expected_base or decl.name.lower() != norm_name.split("/")[-1]:
            raise QuestTypeError(
                f"Interface declared in '{file_path.name}' has name '{decl.name}', which does not match file name"
            )

        saved_dir = env.current_dir
        env.current_dir = file_path.parent
        env._loading_interfaces.append(canon_name)
        try:
            with env.unit_names():
                typed_iface = elaborate_interface(decl, env)
        finally:
            env._loading_interfaces.pop()
            env.current_dir = saved_dir
        if decl.name != name:
            env.register_interface(decl.name, typed_iface.scope)
        return _register(typed_iface.scope)


def load_module(name: str, expected_interface: str, env: Environment) -> TypedModule:
    """Loads, validates, and elaborates module `name`, as imported from
    env.current_dir.

    Loaded modules are shared by all importers as units of env.units, keyed by
    canonical name (docs/modules.md §2.3); modules without a source file
    (builtins and prebuilt objects) by the name imported.
    """
    resolved = resolve_module(name, env)
    file_path = resolved.source
    canon_name = resolved.canonical_name
    unit = env.units.unit(UnitKind.MODULE, canon_name)
    if unit.typed_module is not None:
        return unit.typed_module

    # Cycle detection
    if canon_name.lower() in [x.lower() for x in env._loading_modules]:
        chain = env._loading_modules + [canon_name]
        raise QuestTypeError(
            f"Cyclic dependency detected in module imports: {' -> '.join(chain)}"
        )

    def _synthesize_precompiled_module() -> TypedModule:
        """The typed module of a module whose body is not elaborated here: a
        prebuilt object, a module separate C compilation builds on its own, or
        one with fresh artifacts in a typecheck-only run (the cases below). It
        has no bindings (is_precompiled), only an export scope made from its
        interface, loaded if need be, which is registered under the module's
        canonical name and the name imported, and recorded on the unit so that
        every importer shares it."""
        target_interface_scope = env.lookup_interface(expected_interface)
        if target_interface_scope is None:
            target_interface_scope = load_interface(expected_interface, env)

        # All importers share one export scope (docs/modules.md §2.3). Name
        # opaque exported types after the module's declared name, as elaborating
        # its source does. An exported type that the module's source defines as
        # an external type (Let T = external "...") has that definition, as
        # in a separately compiled module (raised.T must be the type of an else
        # binder, docs/raised.md section 3.2).
        module_export_scope = unit.export_scope
        if module_export_scope is None:
            module_export_scope = create_module_export_scope(
                declared_module_name(file_path, canon_name), canon_name, target_interface_scope, env,
                concrete_defs=extract_module_external_types(file_path),
            )
            unit.export_scope = module_export_scope
        env.register_module(canon_name, module_export_scope)
        if name != canon_name:
            env.register_module(name, module_export_scope)

        from quest.typechecker.typed_ast import TypedModule
        typed_mod = TypedModule(
            name=canon_name,
            interface_name=expected_interface,
            bindings=(),
            scope=module_export_scope,
            is_precompiled=True,
        )
        unit.typed_module = typed_mod
        return typed_mod

    # A module with a source is known by its canonical name; prebuilt objects
    # without one are known by name.
    if unit.precompiled:
        return _synthesize_precompiled_module()

    # Separate compilation of hierarchical modules: importers are typed against
    # the module's interface. Building its object is left to the BuildEngine
    # (docs/build-process.md §7.3).
    if is_c_compilation_mode(env) and ("/" in canon_name or "/" in name) and file_path is not None:
        unit.precompiled = True
        return _synthesize_precompiled_module()

    # A typecheck-only run types a module with fresh artifacts through its
    # interface alone, without elaborating its body (docs/build-process.md
    # §5.2.4). Interpreting needs module bodies.
    if (
        file_path is not None
        and is_typecheck_only(env)
        and has_fresh_module_artifacts(file_path, canon_name, env, resolver=env.units.resolver)
    ):
        unit.precompiled = True
        return _synthesize_precompiled_module()

    if file_path is None:
        # Without a source, the module's canonical name is the name imported
        obj_file = resolve_object_file(name, env.current_dir, env.include_paths)
        if obj_file is not None or unit.precompiled:
            unit.precompiled = True
            return _synthesize_precompiled_module()

        searched = _searched_dirs(env)
        norm_name = name.lower()
        raise QuestTypeError(
            f"Undefined module '{name}': cannot find module file for '{name}' "
            f"(looked for '{norm_name}.mod.quest' or '{norm_name}.o' in {searched})"
        )

    try:
        source_text = read_source(file_path)
    except OSError as err:
        raise QuestTypeError(f"Error reading module file '{file_path}': {err}")

    source_map = SourceMap(source_text, display_file_name(file_path))
    with env.unit_source(source_map):
        prog = parse_unit(source_text, file_path, source_map)

        if not isinstance(prog, ast.Program):
            raise QuestTypeError(f"Malformed parse result in '{file_path}'")

        if len(prog.phrases) != 1:
            raise QuestTypeError(
                f"Module file '{file_path.name}' must contain only a single module definition, "
                f"but found {len(prog.phrases)} phrases"
            )

        decl = prog.phrases[0]
        if not isinstance(decl, ast.ModuleDecl):
            raise QuestTypeError(
                f"Expected module definition in '{file_path.name}', but found {type(decl).__name__}"
            )

        norm_name = name.lower()
        expected_base = file_path.name.split(".")[0].lower()
        if decl.name.lower() != expected_base or decl.name.lower() != norm_name.split("/")[-1]:
            raise QuestTypeError(
                f"Module declared in '{file_path.name}' has name '{decl.name}', which does not match file name"
            )

        if (
            decl.interface_name != expected_interface
            and decl.interface_name.split("/")[-1] != expected_interface
            and decl.interface_name != expected_interface.split("/")[-1]
        ):
            raise QuestTypeError(
                f"Module '{decl.name}' in '{file_path.name}' implements interface '{decl.interface_name}', "
                f"expected '{expected_interface}'"
            )

        # The interface the importer expects, which the module's header names
        # unless it cannot be resolved from the module's directory (a
        # hierarchical path relative to the program's directory, which is not
        # searched).
        importer_interface = env.lookup_interface(expected_interface)

        saved_dir = env.current_dir
        saved_scope = env.current_scope
        env.current_dir = file_path.parent
        env._loading_modules.append(canon_name)
        try:
            # The module is elaborated with its own interface and module names,
            # resolved from its directory.
            with env.unit_names():
                if importer_interface is not None and resolve_interface(decl.interface_name, env).unit_file is None:
                    env.register_interface(decl.interface_name, importer_interface)
                elif env.lookup_interface(decl.interface_name) is None:
                    load_interface(decl.interface_name, env)

                from quest.types.env import Scope
                temp_scope = Scope(parent=env.base_scope, name=f"temp_load_{decl.name}")
                env.current_scope = temp_scope
                typed_mod = elaborate_module(decl, env)
        finally:
            env.current_scope = saved_scope
            env._loading_modules.pop()
            env.current_dir = saved_dir

        # The module is named in C symbols by its canonical name, as importers
        # refer to it. Mangling ignores case, and a name differing only in case
        # (arrayOp) is kept, as builtin modules are known by it.
        if typed_mod.name.lower() != canon_name.lower():
            from dataclasses import replace
            typed_mod = replace(typed_mod, name=canon_name)

        # Importers look the export scope up by the path they imported.
        env.register_module(name, typed_mod.scope)
        if canon_name != name:
            env.register_module(canon_name, typed_mod.scope)
        unit.typed_module = typed_mod
        return typed_mod


register_unit_loader(load_interface, load_module)
