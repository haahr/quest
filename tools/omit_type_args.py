"""Omits the written type arguments that inference finds, throughout
questlang/ or the project libraries (docs/type-system.md section 6.9's
--report-inferable), in two commits:

    tools/omit-type-args                  equal types (the default)
    tools/omit-type-args --libraries      lib/'s project libraries (lib/DIR/*), not questlang/
    tools/omit-type-args --mode exact     only the same type nodes, spelled as written
    tools/omit-type-args --no-commit      leave the edits uncommitted (the second pass's
                                          report is then of the first pass's edits)
    tools/omit-type-args --no-compare     skip the comparison at the end

1. The compiler is built and reports (--report-inferable) over the driver,
   which imports all of questlang/; with --libraries, over a program that
   imports each project library whose interface is sound (an unsound one may
   be imported only by an unsound module; its module is reported when another
   library imports it). The flat modules, lib/*.quest, are Cardelli's, and
   are left as they are.
2. The calls inferable from their value arguments alone lose their type
   arguments, by the byte ranges the report gives; the compiler (and with
   --libraries, that program) is built from the result (it must build, since
   each call's type is unchanged); commit.
3. The compiler reports again, and the calls inferable only with their
   expected type lose theirs. A call can lose its expected type when the call
   around it loses its own type arguments, so the compiler is built, and the
   call around each error it reports is restored, until it builds; commit.
4. tools/compare-codegen (--libraries too, when given) compares every unit's
   arm64 assembly with the starting commit's, by one compiler: anything but
   source positions differing means some pass tells the old spelling from the
   new.

Each commit is formatted first (quest fmt -w), since a shorter call may fit
on fewer lines. The working tree must be clean. The exit status is 0 when every step
succeeds and the code compares equal, 1 when the code differs, and 2 when a
step fails.
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parent.parent
STAGE2 = ROOT_DIR / ".build" / "quest-stages" / "stage2" / "quest"
DRIVER = "questlang/driver/main.quest"
FROM_ARGUMENTS = "from the arguments"
WITH_EXPECTED = "with the expected type"
REPORT = re.compile(r"^(?P<file>[^:\n]+):(?P<line>\d+):(?P<col>\d+): type arguments can be inferred "
                    r"(?P<kind>from the arguments|with the expected type) \[(?P<start>\d+) (?P<end>\d+)\]$")
ERROR = re.compile(r"^(?P<file>[^:\s]+\.quest):(?P<line>\d+):(?P<col>\d+): error", re.M)
INTERFACE = re.compile(r"^(?P<unsound>unsound )?interface (?P<name>\w+)", re.M)


@dataclass(frozen=True)
class Call:
    """A reported call: its file (relative to the root), the byte offset where
    it starts, its type arguments' byte range, and its kind."""
    file: str
    offset: int
    start: int
    end: int
    kind: str


def line_starts(data: bytes) -> list[int]:
    """The byte offset of each line's start, line 1 first."""
    starts = [0]
    for i, b in enumerate(data):
        if b == 0x0A:
            starts.append(i + 1)
    return starts


def in_scope(file: str, libraries: bool) -> bool:
    """Whether file, relative to the root, is one the tool edits: in
    questlang/, or with libraries, a project library's (lib/DIR/FILE)."""
    if libraries:
        parts = file.split("/")
        return len(parts) == 3 and parts[0] == "lib"
    return file.startswith("questlang/")


def relative(file: str, root: Path) -> str | None:
    """file relative to root, or None when it is outside it."""
    path = Path(file)
    if path.is_absolute():
        try:
            path = path.relative_to(root)
        except ValueError:
            return None
    return path.as_posix()


def parse_report(text: str, root: Path, read=lambda path: path.read_bytes(), libraries: bool = False) -> list[Call]:
    """The calls a report lists in root's questlang/ (or with libraries, its
    project libraries), each once."""
    calls: set[Call] = set()
    starts: dict[str, list[int]] = {}
    for line in text.splitlines():
        m = REPORT.match(line)
        if not m:
            continue
        file = relative(m["file"], root)
        if file is None or not in_scope(file, libraries):
            continue
        if file not in starts:
            starts[file] = line_starts(read(root / file))
        offset = starts[file][int(m["line"]) - 1] + int(m["col"]) - 1
        calls.add(Call(file, offset, int(m["start"]), int(m["end"]), m["kind"]))
    return sorted(calls, key=lambda c: (c.file, c.start))


@dataclass
class Edited:
    """A file's text with some calls' type arguments deleted, and where each
    call starts in it."""
    data: bytes
    offsets: dict[Call, int]


def omit(data: bytes, calls: list[Call]) -> Edited:
    """data without the type arguments of calls, which are all in it."""
    out = bytearray()
    pos = 0
    deleted: list[tuple[int, int]] = []
    for call in sorted(calls, key=lambda c: c.start):
        if call.start < pos or data[call.start:call.start + 1] != b":":
            raise ValueError(f"{call.file}: no type arguments at byte {call.start}")
        out += data[pos:call.start]
        deleted.append((call.start, call.end))
        pos = call.end
    out += data[pos:]
    offsets = {c: c.offset - sum(e - s for s, e in deleted if e <= c.offset) for c in calls}
    return Edited(bytes(out), offsets)


def enclosing(edited: Edited, offset: int) -> Call | None:
    """The call whose start most closely precedes offset in the edited text:
    the one an error at offset is most likely in."""
    before = [(start, call) for call, start in edited.offsets.items() if start <= offset]
    return max(before, key=lambda pair: pair[0])[1] if before else None


def run(*command: str, check: bool = True) -> subprocess.CompletedProcess:
    process = subprocess.run(command, cwd=ROOT_DIR, capture_output=True, text=True)
    if check and process.returncode != 0:
        sys.exit(f"omit-type-args: {' '.join(command)} failed:\n{process.stdout}{process.stderr}")
    return process


def library_program(root: Path) -> str:
    """A program importing each of root's project libraries whose interface
    is sound, each under a name of its own (two may share their last name)."""
    lines = []
    for interface in sorted((root / "lib").glob("*/*.int.quest")):
        m = INTERFACE.search(interface.read_text(encoding="utf-8"))
        if m is None or m["unsound"]:
            continue
        unit = interface.relative_to(root / "lib").as_posix().removesuffix(".int.quest")
        lines.append(f"import m{len(lines)} = {unit} : {unit.rsplit('/', 1)[0]}/{m['name']}")
    return "\n".join(lines + ["ok"]) + "\n"


def compile_target(libraries: bool, tmp: str, *options: str) -> subprocess.CompletedProcess:
    """The driver, or with libraries the program importing them, compiled by
    stage 2 with options into tmp, from the root's lib/."""
    target = DRIVER
    if libraries:
        target = str(Path(tmp) / "libraries.quest")
        Path(target).write_text(library_program(ROOT_DIR), encoding="utf-8")
    command = [str(STAGE2), "compile", *options, "-j", "8", "--build-dir", str(Path(tmp) / "build"),
               "-o", str(Path(tmp) / "quest"), target]
    return subprocess.run(command, cwd=ROOT_DIR, capture_output=True, text=True,
                          env={**os.environ, "QUEST_HOME": str(ROOT_DIR)})


def build(libraries: bool) -> subprocess.CompletedProcess:
    """The compiler built, and with libraries, the program importing them
    compiled: the first that fails, or the last."""
    built = run(str(ROOT_DIR / "quest"), "-e", "ok", check=False)
    if built.returncode != 0 or not libraries:
        return built
    with tempfile.TemporaryDirectory(prefix="omit-type-args-") as tmp:
        return compile_target(True, tmp)


def report(mode: str, libraries: bool) -> list[Call]:
    with tempfile.TemporaryDirectory(prefix="omit-type-args-") as tmp:
        process = compile_target(libraries, tmp, f"--report-inferable={mode}")
    if process.returncode != 0:
        sys.exit(f"omit-type-args: the report failed:\n{process.stdout}{process.stderr}")
    return parse_report(process.stderr, ROOT_DIR, libraries=libraries)


def write(calls: list[Call], base: dict[str, bytes]) -> dict[str, Edited]:
    """Each file of calls, edited from its text in base (read into base the
    first time), written."""
    by_file: dict[str, list[Call]] = {}
    for call in calls:
        by_file.setdefault(call.file, []).append(call)
    edited = {}
    for file, its in by_file.items():
        if file not in base:
            base[file] = (ROOT_DIR / file).read_bytes()
        edited[file] = omit(base[file], its)
        (ROOT_DIR / file).write_bytes(edited[file].data)
    return edited


def restore(base: dict[str, bytes]) -> None:
    for file, data in base.items():
        (ROOT_DIR / file).write_bytes(data)


def commit(message: str, libraries: bool) -> None:
    # A call made shorter may let quest fmt join its lines, which tools/check's
    # format suite asks of the tree
    tree = "lib" if libraries else "questlang"
    run(str(ROOT_DIR / "quest"), "fmt", "-w", tree)
    run("git", "add", "-u", tree)
    run("git", "commit", "-q", "-m", message + "\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--mode", choices=("equal", "exact"), default="equal")
    parser.add_argument("--no-commit", action="store_true")
    parser.add_argument("--no-compare", action="store_true")
    parser.add_argument("--libraries", action="store_true")
    args = parser.parse_args()
    if run("git", "status", "--porcelain", "--untracked-files=no").stdout.strip():
        sys.exit("omit-type-args: the working tree has changes")
    base = run("git", "rev-parse", "HEAD").stdout.strip()

    # 1 and 2: the calls inferable from their arguments
    libraries = args.libraries
    where = "the project libraries" if libraries else "questlang/"
    if build(libraries).returncode != 0:
        sys.exit("omit-type-args: the compiler does not build")
    first = [c for c in report(args.mode, libraries) if c.kind == FROM_ARGUMENTS]
    write(first, {})
    built = build(libraries)
    if built.returncode != 0:
        print(built.stdout + built.stderr, file=sys.stderr)
        return 2
    print(f"omit-type-args: {len(first)} calls inferable from their arguments", file=sys.stderr)
    if not args.no_commit and first:
        commit(f"Omit the type arguments inference finds from a call's arguments, in {where}\n\n"
               f"tools/omit-type-args --mode {args.mode}: the {len(first)} calls whose written type arguments\n"
               f"inference finds from their value arguments alone.", libraries)

    # 3: those that need their expected type, restoring the calls the build rejects
    second = [c for c in report(args.mode, libraries) if c.kind == WITH_EXPECTED]
    excluded: set[Call] = set()
    texts: dict[str, bytes] = {}
    while True:
        kept = [c for c in second if c not in excluded]
        restore(texts)
        edited = write(kept, texts)
        built = build(libraries)
        if built.returncode == 0:
            break
        errors = [(relative(m["file"], ROOT_DIR), int(m["line"]), int(m["col"]))
                  for m in ERROR.finditer(built.stdout + built.stderr)]
        rejected = set()
        for file, line, col in errors:
            if file in edited:
                offset = line_starts(edited[file].data)[line - 1] + col - 1
                call = enclosing(edited[file], offset)
                if call is not None:
                    rejected.add(call)
        if not rejected:
            print(built.stdout + built.stderr, file=sys.stderr)
            return 2
        excluded |= rejected
    print(f"omit-type-args: {len(kept)} calls inferable with their expected type ({len(excluded)} restored)",
          file=sys.stderr)
    if not args.no_commit and kept:
        commit(f"Omit the type arguments inference finds with a call's expected type, in {where}\n\n"
               f"tools/omit-type-args --mode {args.mode}: the {len(kept)} calls whose written type arguments\n"
               f"inference finds only with the type the context expects of the call, found after the first\n"
               f"pass; {len(excluded)} that the build then rejected keep theirs.", libraries)

    # 4: the code, against the starting commit's
    if args.no_compare:
        return 0
    compare = [str(ROOT_DIR / "tools" / "compare-codegen"), "--base", base] + (["--libraries"] if libraries else [])
    return subprocess.run(compare, cwd=ROOT_DIR).returncode


if __name__ == "__main__":
    sys.exit(main())
