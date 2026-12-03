"""Build proposal B5: research binary drop (scripts/lab_bin_drop.py) on fake executables in a temporary git repo."""
import hashlib
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "scripts" / "lab_bin_drop.py"
_spec = importlib.util.spec_from_file_location("lab_bin_drop", SCRIPT)
lbd = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(lbd)

COMMIT_TIME = 1767225600  # 2026-01-01T00:00:00Z


def sha(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


class LabBinDropTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_labbin_"))
        self.repo = self.tmp / "repo"
        self.repo.mkdir()
        self.git("init", "-q")
        self.git("config", "user.email", "lab")
        self.git("config", "user.name", "lab")
        self.git("config", "core.autocrlf", "false")
        (self.repo / "docs" / "lab").mkdir(parents=True)
        (self.repo / "README.txt").write_text("x\n", encoding="utf-8")
        (self.repo / "docs" / "lab" / "note.md").write_text("n\n", encoding="utf-8")
        (self.repo / ".gitignore").write_text("build/\nout/\n", encoding="utf-8")
        self.git("add", "-A")
        env = dict(os.environ, GIT_COMMITTER_DATE=f"@{COMMIT_TIME} +0000", GIT_AUTHOR_DATE=f"@{COMMIT_TIME} +0000")
        subprocess.run(["git", "-C", str(self.repo), "commit", "-q", "-m", "init"], check=True, env=env)
        self.head = self.git("rev-parse", "HEAD").strip()
        self.short = self.git("rev-parse", "--short", "HEAD").strip()

        self.build = self.repo / "build" / "windows-msvc" / "Release"
        self.build.mkdir(parents=True)
        for n in lbd.EXES:
            (self.build / f"{n}.exe").write_bytes(f"fake exe {n}\n".encode())
        (self.build / "projectm_stub.dll").write_bytes(b"fake build dll\n")
        (self.build / "Qt6Core.dll").write_bytes(b"fake qt dll in build dir\n")
        self.qt_bin = self.tmp / "qt" / "bin"
        self.qt_bin.mkdir(parents=True)
        self.out = self.tmp / "out" / "lab-bin"

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def git(self, *args):
        return subprocess.run(["git", "-C", str(self.repo), *args], check=True, capture_output=True, text=True).stdout

    def run_drop(self, *extra):
        args = ["--repo", str(self.repo), "--build-dir", str(self.build), "--out", str(self.out),
                "--qt-bin", str(self.qt_bin), "--timeout", "10", *extra]
        return lbd.main(args)

    def manifest(self, short=None):
        return json.loads((self.out / (short or self.short) / "manifest.json").read_text(encoding="utf-8"))

    def test_manifest_fields_hashes_and_latest(self):
        self.assertEqual(self.run_drop(), 0)
        m = self.manifest()
        self.assertEqual(m["commit"], self.head)
        self.assertEqual(m["short_sha"], self.short)
        self.assertFalse(m["dirty"])
        self.assertEqual(m["build_preset"], "windows-msvc-release")
        self.assertRegex(m["created_utc"], r"^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d+Z$")
        self.assertEqual(m["executables"], [f"{n}.exe" for n in lbd.EXES])
        expected = {f"{n}.exe": sha(self.build / f"{n}.exe") for n in lbd.EXES}
        expected["projectm_stub.dll"] = sha(self.build / "projectm_stub.dll")
        self.assertEqual(m["sha256"], expected)  # Qt DLLs from the build dir are never copied as build DLLs
        drop = self.out / self.short
        for rel, digest in m["sha256"].items():
            self.assertEqual(sha(drop / rel), digest)
        # copied, not moved
        for n in lbd.EXES:
            self.assertTrue((self.build / f"{n}.exe").is_file())
        # fake Qt kit without windeployqt -> announced env-script fallback
        self.assertEqual(m["qt_deploy"]["method"], "env-script")
        self.assertIn("windeployqt.exe not found", m["qt_deploy"]["windeployqt_error"])
        self.assertIn(str(self.qt_bin), (drop / "env.cmd").read_text(encoding="utf-8"))
        self.assertTrue((drop / "env.ps1").is_file())
        # fake executables cannot run: every capture is recorded as unavailable with the error
        self.assertEqual(set(m["captures"]), {"midigenesis catalog", "midigenesis strategies",
                                              "midigenesis_mcp --print-catalog"})
        for c in m["captures"].values():
            self.assertEqual(c["status"], "unavailable")
            # never started: a non-PE ".exe" would raise a modal Windows dialog and hang
            self.assertIn("not a Windows executable", c["error"])
        self.assertEqual((self.out / "LATEST.txt").read_text(encoding="utf-8").strip(), self.short)
        self.assertEqual([p.name for p in self.out.iterdir() if p.name.startswith(".")], [])

    def test_dirty_flag_excludes_docs_lab(self):
        (self.repo / "docs" / "lab" / "note.md").write_text("changed\n", encoding="utf-8")
        (self.repo / "docs" / "lab" / "new.md").write_text("new\n", encoding="utf-8")
        self.assertEqual(self.run_drop(), 0)
        self.assertFalse(self.manifest()["dirty"])
        (self.repo / "README.txt").write_text("changed\n", encoding="utf-8")
        self.assertEqual(self.run_drop(), 0)
        m = self.manifest()
        self.assertTrue(m["dirty"])
        self.assertEqual(m["dirty_paths"], ["README.txt"])

    def test_prune_keeps_newest_and_never_current(self):
        for i, name in enumerate(("aaaaaaa", "bbbbbbb", "ccccccc")):
            d = self.out / name
            d.mkdir(parents=True)
            (d / "manifest.json").write_text(json.dumps({"created_utc": f"2026-01-0{i + 1}T00:00:00Z"}), encoding="utf-8")
        (self.out / "notadrop").mkdir()
        self.assertEqual(self.run_drop("--keep", "3"), 0)
        names = sorted(p.name for p in self.out.iterdir() if p.is_dir())
        self.assertEqual(names, sorted(["bbbbbbb", "ccccccc", self.short, "notadrop"]))
        self.assertEqual(self.run_drop("--keep", "0"), 0)
        names = sorted(p.name for p in self.out.iterdir() if p.is_dir())
        self.assertEqual(names, sorted([self.short, "notadrop"]))

    def test_stale_and_missing_refused(self):
        old = COMMIT_TIME - 3600
        os.utime(self.build / "midigenesis_ws.exe", (old, old))
        self.assertEqual(self.run_drop(), lbd.EXIT_REFUSED)
        self.assertFalse(self.out.exists())
        self.assertEqual(self.run_drop("--allow-stale"), 0)
        self.assertEqual(self.manifest()["stale_executables"], ["midigenesis_ws.exe"])
        (self.build / "mg_qt_tests.exe").unlink()
        self.assertEqual(self.run_drop("--allow-stale"), lbd.EXIT_REFUSED)

    def test_dry_run_writes_nothing(self):
        with mock.patch("sys.stdout") as out:
            self.assertEqual(self.run_drop("--dry-run"), 0)
        text = "".join(c.args[0] for c in out.write.call_args_list)
        self.assertIn(f"short {self.short}", text)
        self.assertIn("dll projectm_stub.dll", text)
        self.assertIn(f"LATEST.txt -> {self.short}", text)
        self.assertFalse(self.out.exists())

    def test_rerun_same_commit_replaces_drop(self):
        self.assertEqual(self.run_drop(), 0)
        first = self.manifest()["created_utc"]
        (self.build / "midigenesis.exe").write_bytes(b"rebuilt\n")
        self.assertEqual(self.run_drop(), 0)
        m = self.manifest()
        self.assertGreater(m["created_utc"], first)
        self.assertEqual(m["sha256"]["midigenesis.exe"], hashlib.sha256(b"rebuilt\n").hexdigest())
        self.assertEqual([p.name for p in self.out.iterdir() if p.name.startswith(".")], [])

    def test_cli_under_isolated_python(self):
        r = subprocess.run([sys.executable, "-I", str(SCRIPT), "--repo", str(self.repo), "--build-dir", str(self.build),
                            "--out", str(self.out), "--qt-bin", str(self.qt_bin), "--timeout", "10"],
                           capture_output=True, text=True, timeout=120)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertIn("lab_bin_drop: OK", r.stdout)
        self.assertIn("deploy=env-script", r.stdout)


class HelperTest(unittest.TestCase):
    def test_porcelain_paths(self):
        text = ' M README.txt\nR  old.txt -> docs/lab/new.txt\n?? "docs/lab/with space.md"\n'
        self.assertEqual(lbd.porcelain_paths(text), ["README.txt", "old.txt", "docs/lab/new.txt",
                                                     "docs/lab/with space.md"])

    def test_pe_imports(self):
        with tempfile.TemporaryDirectory() as d:
            fake = Path(d) / "fake.exe"
            fake.write_bytes(b"not a PE")
            self.assertIsNone(lbd.pe_imports(fake))
        if os.name == "nt":
            imports = lbd.pe_imports(Path(sys.executable))
            self.assertIsNotNone(imports)
            self.assertTrue(any(n.lower().endswith(".dll") for n in imports), imports)

    def test_capture_ok_and_failure(self):
        calls = []

        def fake_run(cmd, **kw):
            calls.append(cmd)
            if cmd[-1] == "strategies":
                return subprocess.CompletedProcess(cmd, 3, b"", b"bad command")
            return subprocess.CompletedProcess(cmd, 0, f"out of {cmd[-1]}\n".encode(), b"")

        with tempfile.TemporaryDirectory() as d, mock.patch.object(lbd.subprocess, "run", side_effect=fake_run):
            for n in ("midigenesis", "midigenesis_mcp"):  # MZ header: treated as a Windows executable
                (Path(d) / f"{n}.exe").write_bytes(b"MZ fake image")
            res = lbd.capture(Path(d), None, "windeployqt", 5)
        self.assertEqual(res["midigenesis catalog"], {"status": "ok", "stdout": "out of catalog\n"})
        self.assertEqual(res["midigenesis strategies"]["status"], "unavailable")
        self.assertIn("exit 3: bad command", res["midigenesis strategies"]["error"])
        self.assertEqual(res["midigenesis_mcp --print-catalog"]["status"], "ok")
        self.assertEqual(len(calls), 3)


if __name__ == "__main__":
    unittest.main()
