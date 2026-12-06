"""Tests where the releases of the self-hosted compiler live, and how
tools/release changes which is current (docs/release-compiler.md section 1):
the links it points, the rollback that swaps them, the removal of the
releases neither names, and the install of one outside them, in a directory
QUEST_RELEASE_DIR names."""

from __future__ import annotations

import importlib.util
import io
import json
import os
import shutil
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest import mock

from quest.testing import releases

ROOT_DIR = Path(__file__).resolve().parent.parent.parent


def load_release_tool(directory: Path):
    """tools/release.py, loaded with its releases in directory."""
    with mock.patch.dict(os.environ, {"QUEST_RELEASE_DIR": str(directory)}):
        spec = importlib.util.spec_from_file_location("release_tool", ROOT_DIR / "tools" / "release.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    return module


class ReleasesTest(unittest.TestCase):
    def setUp(self) -> None:
        self.directory = Path(tempfile.mkdtemp(prefix="quest-releases-")).resolve()
        self.addCleanup(shutil.rmtree, self.directory, True)
        self.tool = load_release_tool(self.directory)
        # publish removes its worktree before and after a cut, with
        # shutil.rmtree, which the tests don't mock: never the real one, where
        # a cut may be running (the root too, since publish names the worktree
        # by its path from the root)
        self.tool.ROOT_DIR = self.directory
        self.tool.PUBLISH_WORKTREE = self.directory / ".build" / "release-publish"

    def release(self, commit: str) -> Path:
        """A release directory for commit, with a description show reads."""
        path = self.directory / commit
        path.mkdir()
        (path / "release.json").write_text(json.dumps({"commit": commit, "abi": 1, "producer": "test",
                                                       "date": "today"}), encoding="utf-8")
        return path

    def test_directory_named_by_the_environment(self) -> None:
        with mock.patch.dict(os.environ, {"QUEST_RELEASE_DIR": str(self.directory)}):
            self.assertEqual(releases.releases_dir(ROOT_DIR), self.directory)
            self.assertIsNone(releases.current_release(ROOT_DIR))
            self.tool.point(self.tool.CURRENT, self.release("a" * 40))
            self.assertEqual(releases.current_release(ROOT_DIR), self.directory / ("a" * 40))

    def test_directory_shared_by_worktrees(self) -> None:
        with mock.patch.dict(os.environ, {}, clear=False):
            os.environ.pop("QUEST_RELEASE_DIR", None)
            self.assertEqual(releases.releases_dir(ROOT_DIR).name, "quest-release")

    def test_rollback_swaps_current_and_previous(self) -> None:
        old, new = self.release("a" * 40), self.release("b" * 40)
        self.tool.point(self.tool.PREVIOUS, old)
        self.tool.point(self.tool.CURRENT, new)
        with redirect_stdout(io.StringIO()):
            self.tool.rollback()
        self.assertEqual(self.tool.target(self.tool.CURRENT), old)
        self.assertEqual(self.tool.target(self.tool.PREVIOUS), new)
        # The links name the releases relatively, so the directory can move
        self.assertEqual(os.readlink(self.tool.CURRENT), "a" * 40)

    def test_removes_releases_neither_link_names(self) -> None:
        kept = [self.release("a" * 40), self.release("b" * 40)]
        stale = self.release("c" * 40)
        in_progress = self.directory / "new-cccccccc-1"
        in_progress.mkdir()
        self.tool.point(self.tool.PREVIOUS, kept[0])
        self.tool.point(self.tool.CURRENT, kept[1])
        with self.tool.locked():
            self.tool.remove_unnamed()
        self.assertTrue(all(path.is_dir() for path in kept))
        self.assertFalse(stale.exists())
        self.assertTrue(in_progress.is_dir())

    def test_install_copies_the_current_release_and_writes_its_command(self) -> None:
        prefix = Path(tempfile.mkdtemp(prefix="quest-install-")).resolve()
        self.addCleanup(shutil.rmtree, prefix, True)
        commits = ["a" * 40, "b" * 40]
        command = prefix / "bin" / "quest"
        # verify would run the release's binary, which these releases lack
        with mock.patch.object(self.tool, "verify", return_value=""), redirect_stdout(io.StringIO()):
            for commit in commits:
                self.tool.point(self.tool.CURRENT, self.release(commit))
                self.tool.install(prefix)
                self.assertIn(str(prefix / "share" / "quest" / commit / "quest"), command.read_text())
            # Each is kept, and survives the releases' removal of it
            shutil.rmtree(self.directory / commits[0])
            self.assertTrue(all((prefix / "share" / "quest" / commit / "release.json").is_file() for commit in commits))
            self.assertTrue(os.access(command, os.X_OK))
            # A command it did not write is left alone
            command.write_text("#!/bin/sh\n", encoding="utf-8")
            with self.assertRaises(SystemExit):
                self.tool.install(prefix)
            self.assertEqual(command.read_text(), "#!/bin/sh\n")

    def test_publish_cuts_installs_and_pushes_the_page_of_one_commit(self) -> None:
        commit = "c" * 40
        runs = []

        def run(command, **options):
            runs.append([str(part) for part in command])
            if "release.py" in runs[-1][1]:
                self.tool.point(self.tool.CURRENT, self.release(commit))
            return mock.Mock(returncode=0)

        prefix = self.directory / "prefix"
        with mock.patch.object(self.tool, "git", return_value=commit), \
                mock.patch.object(self.tool, "install") as install, \
                mock.patch.object(self.tool.subprocess, "run", side_effect=run), redirect_stdout(io.StringIO()):
            self.tool.publish("python", prefix, "release", "arm64", False)
            cut, page = runs[0], runs[-1]
            self.assertEqual(cut[2:], ["--seed", "release", "--backend", "arm64"])
            self.assertEqual(page[1:], [commit, "--push"])
            install.assert_called_once_with(prefix)
            # Run again, the commit is current: installed and published, not cut
            runs.clear()
            self.tool.publish("python", prefix, "release", "arm64", False)
            self.assertFalse(any("release.py" in command[1] for command in runs if len(command) > 1))
            self.assertEqual(runs[-1][1:], [commit, "--push"])

    def test_publish_stops_when_the_cut_fails(self) -> None:
        def run(command, **options):
            return mock.Mock(returncode=1 if "release.py" in str(command[1]) else 0)

        with mock.patch.object(self.tool, "git", return_value="d" * 40), \
                mock.patch.object(self.tool, "install") as install, \
                mock.patch.object(self.tool.subprocess, "run", side_effect=run), redirect_stdout(io.StringIO()):
            with self.assertRaises(SystemExit):
                self.tool.publish("python", self.directory / "prefix", "release", "arm64", False)
            install.assert_not_called()


if __name__ == "__main__":
    unittest.main()
