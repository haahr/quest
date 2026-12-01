"""tools/differential (docs/testing.md section 2.11): a directory's programs
and their modules, the modes a program runs in, how outputs are normalized
and grouped, the list of known disagreements, and, with stand-ins for the
launchers, what a run reports and exits with."""

from __future__ import annotations

import importlib.util
import io
import os
import stat
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent


def load(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


differential = load("tools_differential", ROOT / "tools" / "differential.py")

# A launcher that prints its program's text, or with --no-jit, the text in
# upper case when the program's name starts with "odd"
LAUNCHER = """#!/bin/sh
for last; do :; done
case "$*" in
    *--no-jit*) case "$(basename "$last")" in odd*) tr a-z A-Z < "$last"; exit 0;; esac;;
esac
cat "$last"
"""


class TestDifferential(unittest.TestCase):
    def setUp(self) -> None:
        self.directory = tempfile.TemporaryDirectory()
        self.dir = Path(self.directory.name)

    def tearDown(self) -> None:
        self.directory.cleanup()

    def write(self, name: str, text: str = "") -> Path:
        path = self.dir / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        return path

    def test_programs_are_files_and_directories_with_a_main(self) -> None:
        self.write("b.quest")
        self.write("a/main.quest")
        self.write("a/left.mod.quest")
        self.write("a/left.int.quest")
        self.write("a/right.mod.quest")
        self.write("notes/readme.txt")
        self.write("known.txt")
        programs = differential.programs_in(self.dir)
        self.assertEqual([p.name for p in programs], ["a", "b"])
        self.assertEqual(programs[0].modules, ("left", "right"))
        self.assertEqual(programs[0].main, self.dir / "a" / "main.quest")
        self.assertEqual(programs[1].modules, ())

    def test_a_program_with_modules_runs_in_mixed_builds_too(self) -> None:
        chosen = differential.MODES[:2]
        plain = differential.Program("p", self.dir / "p.quest")
        self.assertEqual(differential.modes_for(plain, chosen, True), chosen)
        modular = differential.Program("m", self.dir / "m" / "main.quest", ("left", "right"))
        names = [m.name for m in differential.modes_for(modular, chosen, True)]
        self.assertEqual(names[2:], ["main=c", "main=ssac", "left=c", "right=c", "left=ssac", "right=ssac"])
        by_name = {m.name: m for m in differential.modes_for(modular, chosen, True)}
        self.assertEqual(by_name["right=c"].options, ("--unit-backend", "right=c"))
        self.assertEqual(differential.modes_for(modular, chosen, False), chosen)

    def test_outputs_are_compared_without_the_directory(self) -> None:
        here = str(self.dir.resolve())
        text = f"{here}/p.quest:1:2: error: no  \nnext\n\n"
        self.assertEqual(differential.normalized(text, self.dir), "p.quest:1:2: error: no\nnext")

    def test_modes_are_grouped_by_output_in_order(self) -> None:
        groups = differential.groups_of({"interp": "1", "jit": "2", "c": "1", "wasm": "3", "arm64": "2"})
        self.assertEqual(groups, [(["interp", "c"], "1"), (["jit", "arm64"], "2"), (["wasm"], "3")])
        self.assertEqual(len(differential.groups_of({"interp": "1", "jit": "1"})), 1)

    def test_the_repl_s_modes_are_compared_with_each_other_alone(self) -> None:
        agree = differential.groups_of({"interp": "1", "jit": "1", "repl": ">> 1", "repl-interp": ">> 1"})
        self.assertEqual(agree, [(["interp", "jit", "repl", "repl-interp"], "1")])
        differ = differential.groups_of({"interp": "1", "jit": "1", "repl": ">> 1", "repl-interp": ">> 2"})
        self.assertEqual(differ, [(["repl"], ">> 1"), (["repl-interp"], ">> 2"), (["interp", "jit"], "1")])

    def test_the_first_difference_names_its_line(self) -> None:
        self.assertIn("line 2", differential.first_difference("a\nb\nc", "a\nx\nc"))
        self.assertIn("(no line)", differential.first_difference("a", "a\nb"))

    def test_known_disagreements_are_read_with_their_reasons(self) -> None:
        path = self.write("known.txt", "# why\n\nfirst §2.1: late read\nsecond\n")
        self.assertEqual(differential.read_known(path), {"first": "§2.1: late read", "second": ""})
        self.assertEqual(differential.read_known(self.dir / "none.txt"), {})

    def test_the_tree_s_known_programs_exist(self) -> None:
        names = {p.name for p in differential.programs_in(differential.PROGRAMS_DIR)}
        for name, reason in differential.read_known(differential.KNOWN_FILE).items():
            self.assertIn(name, names)
            self.assertTrue(reason, f"{name} has no reason")

    def run_tool(self, *arguments: str) -> tuple[int, str]:
        launcher = self.write("launcher", LAUNCHER)
        launcher.chmod(launcher.stat().st_mode | stat.S_IXUSR)
        out = io.StringIO()
        saved = differential.BUILD_DIR
        differential.BUILD_DIR = self.dir / "build"
        try:
            with redirect_stdout(out):
                status = differential.main(["--quest", str(launcher), "--boot", str(launcher),
                                            "--modes", "interp,jit", *arguments])
        finally:
            differential.BUILD_DIR = saved
        return status, out.getvalue()

    def test_a_run_reports_disagreements_and_fails(self) -> None:
        even = self.write("programs/even.quest", "same\n")
        odd = self.write("programs/odd.quest", "text\n")
        status, out = self.run_tool(str(even))
        self.assertEqual(status, 0)
        self.assertIn("agree  even (2 modes)", out)
        status, out = self.run_tool(str(even), str(odd))
        self.assertEqual(status, 1)
        self.assertIn("DIFFER odd", out)
        self.assertIn("  interp\n  jit\n", out)
        self.assertIn("TEXT", out)
        self.assertIn("2 programs, 1 failed", out)

    def test_the_launcher_script_finds_python(self) -> None:
        launcher = ROOT / "tools" / "differential"
        self.assertTrue(os.access(launcher, os.X_OK))
        self.assertIn("differential.py", launcher.read_text())


if __name__ == "__main__":
    unittest.main()
