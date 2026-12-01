"""Runs each program of tests/differential in every mode the compilers have and
reports the programs whose modes disagree (docs/testing.md section 2.11).

    tools/differential                      every program, in every mode
    tools/differential -k order             the programs whose names contain "order"
    tools/differential --modes interp,jit   only these modes
    tools/differential --list-modes         the modes, and what each runs
    tools/differential FILE.quest ...       other programs, such as one being written
    tools/differential -v                   each group's output, for a disagreement

The REPL's two modes (repl and repl-interp) take the program as quest -i's
input; their output has prompts and the phrases' values, so they are compared
with each other and not with the rest.

A golden test compares one mode's output with a file, so a mistake every
compiled mode shares passes once its output is the golden. Here nothing is
taken as right: a program's modes are grouped by what they print, and more
than one group is a disagreement, reported with the groups. Which side erred
is for the reader to say (the interpreters have been wrong where every
backend was right).

A program is a .quest file, or a directory with a main.quest and the modules
it imports, which is run in mixed builds too: each module, and the program,
compiled by another backend than the rest. A program ends its own run-time
errors (with try), since an uncaught one is reported differently by each mode.

tests/differential/known.txt lists the programs that disagree today, each
with the reason. A listed program that disagrees is reported as known and
does not fail the run; one that agrees fails it, so that its line is removed
when its bug is fixed. The exit status is 0 when every program agrees or is
known, 1 otherwise.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import os
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parent.parent
PROGRAMS_DIR = ROOT_DIR / "tests" / "differential"
KNOWN_FILE = PROGRAMS_DIR / "known.txt"
BUILD_DIR = ROOT_DIR / ".build" / "differential"


@dataclass(frozen=True)
class Mode:
    """One way of running a program: the launcher (quest or questboot), its
    options, and whether it writes a binary that is then run, or reads the
    program as the REPL's input (quest -i), a phrase at a time. In a mixed
    mode, {module} in an option stands for each of the program's modules in
    turn, which makes a mode for each."""

    name: str
    what: str
    options: tuple[str, ...] = ()
    compiles: bool = False
    bootstrap: bool = False
    repl: bool = False


# The interpreters first: a reader looks for them at the head of a group
MODES = [
    Mode("interp", "quest --no-jit, the tree-walking interpreter", ("--no-jit",)),
    Mode("boot", "questboot, the bootstrap's interpreter", bootstrap=True),
    Mode("ir-core", "the IR interpreter, on the IR as lowered", ("--stop-after", "run_ir_core")),
    Mode("ir", "the IR interpreter, on the IR the backends take", ("--stop-after", "run_ir_described")),
    Mode("jit", "quest, the JIT"),
    Mode("arm64", "quest compile", compiles=True),
    Mode("c", "quest compile --backend c", ("--backend", "c"), compiles=True),
    Mode("ssac", "quest compile --backend ssac", ("--backend", "ssac"), compiles=True),
    Mode("wasm", "quest --backend wasm", ("--backend", "wasm")),
    Mode("whole", "quest compile --whole-program", ("--whole-program",), compiles=True),
    Mode("repl", "quest -i, the program as the REPL's input, each phrase a unit of the JIT's", repl=True),
    Mode("repl-interp", "quest -i --no-jit, the same, interpreted", ("--no-jit",), repl=True),
]

# For a program with modules: one unit compiled by another backend
MIXED = [
    Mode("main=c", "the program by the C backend, its modules by arm64", ("--unit-backend", "main=c"), compiles=True),
    Mode("main=ssac", "the program by ssac", ("--unit-backend", "main=ssac"), compiles=True),
    Mode("{module}=c", "one module by the C backend", ("--unit-backend", "{module}=c"), compiles=True),
    Mode("{module}=ssac", "one module by ssac", ("--unit-backend", "{module}=ssac"), compiles=True),
]


@dataclass(frozen=True)
class Program:
    """A program to run: its name, its main file, and its modules' names (of
    the *.mod.quest files beside a directory's main.quest)."""

    name: str
    main: Path
    modules: tuple[str, ...] = ()


def program_at(path: Path) -> Program:
    """The program a path names: a .quest file, or a directory holding a
    main.quest."""
    if path.is_dir():
        modules = sorted(p.name[: -len(".mod.quest")] for p in path.glob("*.mod.quest"))
        return Program(path.name, path / "main.quest", tuple(modules))
    return Program(path.name[: -len(".quest")] if path.name.endswith(".quest") else path.name, path)


def programs_in(directory: Path) -> list[Program]:
    """The programs of a directory, by name: its .quest files and its
    subdirectories that hold a main.quest."""
    found = [program_at(p) for p in directory.glob("*.quest")]
    found += [program_at(p) for p in directory.iterdir() if p.is_dir() and (p / "main.quest").exists()]
    return sorted(found, key=lambda p: p.name)


def modes_for(program: Program, chosen: list[Mode], mixed: bool) -> list[Mode]:
    """The modes a program runs in: those chosen, and for one with modules,
    the mixed builds, one for each module where a mode names {module}."""
    modes = list(chosen)
    if mixed and program.modules:
        for m in MIXED:
            if "{module}" in m.name:
                for module in program.modules:
                    options = tuple(o.replace("{module}", module) for o in m.options)
                    modes.append(Mode(m.name.replace("{module}", module), m.what, options, m.compiles))
            else:
                modes.append(m)
    return modes


def normalized(output: str, directory: Path) -> str:
    """A run's output as the modes are compared by: without the program's
    directory, which some modes write before a file's name and some do not,
    and without spaces at lines' ends."""
    prefix = str(directory.resolve()) + os.sep
    lines = [line.rstrip() for line in output.replace(prefix, "").splitlines()]
    return "\n".join(lines).rstrip("\n")


def run_mode(program: Program, mode: Mode, quest: Path, boot: Path, timeout: float) -> str:
    """A program's output in a mode (standard output and error together): a
    compiled mode's is the compiler's, then the binary's if there is one."""
    directory = program.main.parent
    build = BUILD_DIR / program.name / mode.name.replace("=", "-")
    build.mkdir(parents=True, exist_ok=True)

    def run(command: list[str], stdin: Path | None = None) -> tuple[int, str]:
        try:
            with open(stdin if stdin else os.devnull) as source:
                done = subprocess.run(command, cwd=directory, stdin=source, stdout=subprocess.PIPE,
                                      stderr=subprocess.STDOUT, timeout=timeout, text=True, errors="replace")
            return done.returncode, done.stdout
        except subprocess.TimeoutExpired as e:
            partial = e.stdout if isinstance(e.stdout, str) else (e.stdout or b"").decode(errors="replace")
            return -1, partial + f"\n[timed out after {timeout:g} s]"

    if mode.bootstrap:
        return normalized(run([str(boot), str(program.main)])[1], directory)
    if mode.repl:
        command = [str(quest), "-i", *mode.options, "--build-dir", str(build)]
        return normalized(run(command, program.main)[1], directory)
    if not mode.compiles:
        command = [str(quest), *mode.options, "--build-dir", str(build), str(program.main)]
        return normalized(run(command)[1], directory)
    binary = build / "program"
    binary.unlink(missing_ok=True)
    command = [str(quest), "compile", *mode.options, "--build-dir", str(build), "-o", str(binary), str(program.main)]
    status, output = run(command)
    if status == 0 and binary.exists():
        output += run([str(binary)])[1]
        binary.unlink(missing_ok=True)
    return normalized(output, directory)


def grouped(outputs: dict[str, str]) -> list[tuple[list[str], str]]:
    """The modes grouped by their outputs, in the modes' order: each group's
    modes and the output they share."""
    groups: list[tuple[list[str], str]] = []
    for mode, output in outputs.items():
        for names, shared in groups:
            if shared == output:
                names.append(mode)
                break
        else:
            groups.append(([mode], output))
    return groups


def groups_of(outputs: dict[str, str]) -> list[tuple[list[str], str]]:
    """The groups a program's modes fall into: one when they agree. The
    REPL's modes, which write prompts and each phrase's value, are compared
    with one another alone; where they or the others disagree, the groups of
    the family that disagrees come first."""
    families = [
        grouped({m: o for m, o in outputs.items() if not m.startswith("repl")}),
        grouped({m: o for m, o in outputs.items() if m.startswith("repl")}),
    ]
    families = [f for f in families if f]
    if all(len(f) == 1 for f in families):
        return [([m for f in families for m in f[0][0]], families[0][0][1])]
    families.sort(key=lambda f: len(f) == 1)
    return [group for f in families for group in f]


def read_known(path: Path) -> dict[str, str]:
    """The programs known to disagree, with their reasons: a line for each,
    the program's name, then the reason; blank lines and those starting with
    # are skipped."""
    known: dict[str, str] = {}
    if path.exists():
        for line in path.read_text().splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                name, _, reason = line.partition(" ")
                known[name] = reason.strip()
    return known


def first_difference(a: str, b: str) -> str:
    """Where two outputs first differ: the line's number and each one's
    line."""
    left, right = a.splitlines(), b.splitlines()
    for i in range(max(len(left), len(right))):
        x = left[i] if i < len(left) else "(no line)"
        y = right[i] if i < len(right) else "(no line)"
        if x != y:
            return f"line {i + 1}:\n      {x[:160]}\n      {y[:160]}"
    return "no difference"


def report(program: Program, groups: list[tuple[list[str], str]], verbose: bool) -> list[str]:
    """A disagreement's lines: each group's modes, where the first two groups
    first differ, and with verbose each group's output."""
    lines = [f"  {' '.join(names)}" for names, _ in groups]
    lines.append("    first differ at " + first_difference(groups[0][1], groups[1][1]))
    if verbose:
        for names, output in groups:
            lines.append(f"    --- {' '.join(names)}")
            lines += ["    " + line for line in output.splitlines()[:40]]
    return lines


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Run programs in every mode and report those whose modes disagree.")
    parser.add_argument("paths", nargs="*", type=Path, help="programs to run instead of tests/differential's")
    parser.add_argument("-k", dest="filter", default="", help="only the programs whose names contain this")
    parser.add_argument("--modes", default="", help="only these modes, separated by commas")
    parser.add_argument("--skip-modes", default="", help="every mode but these")
    parser.add_argument("--no-mixed", action="store_true", help="no mixed builds of the programs with modules")
    parser.add_argument("--list-modes", action="store_true", help="list the modes and stop")
    parser.add_argument("--quest", type=Path, default=ROOT_DIR / "quest", help="the self-hosted compiler's launcher")
    parser.add_argument("--boot", type=Path, default=ROOT_DIR / "questboot", help="the bootstrap's launcher")
    parser.add_argument("--timeout", type=float, default=120.0, help="seconds for each run (default 120)")
    parser.add_argument("-j", "--jobs", type=int, default=4, help="runs at once (default 4)")
    parser.add_argument("-v", "--verbose", action="store_true", help="each group's output, for a disagreement")
    args = parser.parse_args(argv)

    if args.list_modes:
        for m in MODES + MIXED:
            print(f"{m.name:14} {m.what}")
        return 0
    names = {m.name for m in MODES}
    wanted = [n for n in args.modes.split(",") if n]
    skipped = [n for n in args.skip_modes.split(",") if n]
    for n in wanted + skipped:
        if n not in names:
            parser.error(f"no mode {n}: {', '.join(m.name for m in MODES)}")
    chosen = [m for m in MODES if (not wanted or m.name in wanted) and m.name not in skipped]

    programs = [program_at(p.resolve()) for p in args.paths] if args.paths else programs_in(PROGRAMS_DIR)
    programs = [p for p in programs if args.filter in p.name]
    known = {} if args.paths else read_known(KNOWN_FILE)
    # A known disagreement may be between modes not run: only a whole run
    # says whether the program agrees now
    whole_run = not wanted and not skipped and not args.no_mixed

    failed = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        pending = {}
        for program in programs:
            modes = modes_for(program, chosen, not args.no_mixed and not wanted)
            pending[program.name] = (program, [
                (m.name, pool.submit(run_mode, program, m, args.quest, args.boot, args.timeout)) for m in modes])
        for name, (program, runs) in pending.items():
            outputs = {mode: future.result() for mode, future in runs}
            groups = groups_of(outputs)
            if len(groups) == 1:
                if name in known and whole_run:
                    failed += 1
                    print(f"AGREES {name}: remove its line from {KNOWN_FILE.relative_to(ROOT_DIR)} ({known[name]})")
                else:
                    print(f"agree  {name} ({len(outputs)} modes)")
            elif name in known:
                print(f"known  {name}: {known[name]}")
                if args.verbose:
                    print("\n".join(report(program, groups, True)))
            else:
                failed += 1
                print(f"DIFFER {name}")
                print("\n".join(report(program, groups, args.verbose)))
    print(f"{len(programs)} programs, {failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
