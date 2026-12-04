"""MG-291: the quality-gate check rejects every tampered report, and the wording/secret scans find what they must.

Environment (set by CTest): MG_BUILD_DIR, MG_CONFIG, MG_PROBE (+ optional MG_PROBE_PROGRAM, the runner program name). The forbidden terms are assembled from fragments here
too, so this file never contains them.
"""
import contextlib
import copy
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import traceback
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "quality_gate.py"
sys.path.insert(0, str(ROOT / "scripts"))
import quality_gate  # noqa: E402
REPORT = ROOT / "docs" / "lab" / "engineering" / "release" / "quality-gate.json"
TERM_A = "pat" + "ent"
TERM_B = "I" + "P pol" + "icy"


def gate_args():
    args = []
    if os.environ.get("MG_BUILD_DIR"):
        args += ["--build-dir", os.environ["MG_BUILD_DIR"]]
    if os.environ.get("MG_CONFIG"):
        args += ["--config", os.environ["MG_CONFIG"]]
    if os.environ.get("MG_PROBE"):
        args += ["--probe", os.environ["MG_PROBE"]]
        if os.environ.get("MG_PROBE_PROGRAM"):
            args += ["--probe-program", os.environ["MG_PROBE_PROGRAM"]]
    return args


class QualityGateTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg_gate_"))
        cls.base = json.loads(REPORT.read_text(encoding="utf-8"))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def setUp(self):
        self.d = copy.deepcopy(self.base)
        self.path = self.tmp / f"{self._testMethodName}.json"

    def run_tool(self, *args):
        """quality_gate.main(args) in this process (RP-172 D): the repository scan behind every fresh recomputation
        is read once per worker process instead of once per case; exit code and output are those of a CLI run."""
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            try:
                rc = quality_gate.main(list(args))
            except SystemExit as e:
                rc = e.code if isinstance(e.code, int) else (0 if e.code is None else 1)
            except Exception:  # noqa: BLE001 - a crash is a failed run, as with a subprocess
                traceback.print_exc()
                rc = 1
        return subprocess.CompletedProcess(["quality_gate.py", *args], rc, out.getvalue(), err.getvalue())

    def check(self, full=False):
        """Consistency check of the (tampered) report; full=True also compares against the build tree and probe."""
        self.path.write_text(json.dumps(self.d, indent=1), encoding="utf-8")
        return self.run_tool("check", "--file", str(self.path), *(gate_args() if full else []))

    def assertRejected(self, needle, full=False):
        r = self.check(full)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(needle, r.stdout)

    def owner(self, cid):
        return next(c for c in self.d["owner_criteria"] if c["id"] == cid)

    def test_committed_report_passes(self):
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("quality gate report: OK", r.stdout)

    def test_owner_criterion_marked_pass(self):
        self.owner("H1")["status"] = "pass"
        self.assertRejected("H1: owner criterion status must be")

    def test_criterion_removed(self):
        self.d["criteria"] = [c for c in self.d["criteria"] if c["id"] != "T07"]
        self.assertRejected("T07: missing")

    def test_owner_criterion_removed(self):
        self.d["owner_criteria"] = [c for c in self.d["owner_criteria"] if c["id"] != "O4"]
        self.assertRejected("O4: missing")

    def test_static_result_edited(self):
        c = next(c for c in self.d["criteria"] if c["id"] == "T10")
        c["detail"] = "edited"
        self.assertRejected("T10: differs from a fresh recomputation")

    def test_recorded_run_missing_registered_test(self):
        if not os.environ.get("MG_BUILD_DIR"):
            self.skipTest("needs MG_BUILD_DIR (run under CTest)")
        self.d["test_run"]["tests"] = [t for t in self.d["test_run"]["tests"] if t != "core.planner_inline_forms"]
        self.assertRejected("stale: registered test core.planner_inline_forms is not in the recorded run", full=True)

    def test_technical_verdict_inconsistent(self):
        self.d["technical_gate"] = "pass" if self.d["technical_gate"] == "fail" else "fail"
        self.assertRejected("technical_gate: inconsistent")

    def test_release_status_overclaim(self):
        self.d["release_status"] = "release"
        self.assertRejected("release_status: must be 'research preview'")

    def test_good_music_claim_overclaim(self):
        self.d["good_music_claim"] = "permitted"
        self.assertRejected("good_music_claim: must be 'not permitted'")

    def test_failed_test_hidden(self):
        tr = self.d["test_run"]
        if not tr["failed"]:
            tr["failed"] = [tr["tests"][0]]
        t01 = next(c for c in self.d["criteria"] if c["id"] == "T01")
        t01["status"] = "pass"
        self.assertRejected("T01: status does not follow")

    def test_scan_finds_terms_without_printing_them(self):
        d = self.tmp / "scanroot"
        d.mkdir(exist_ok=True)
        (d / "a.md").write_text("line one\nthe " + TERM_A.upper() + " office\n", encoding="utf-8")
        (d / "b.txt").write_text("an " + TERM_B + " here\n", encoding="utf-8")
        (d / "c.txt").write_text("clean text\n", encoding="utf-8")
        r = self.run_tool("scan", "--root", str(d))
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("a.md:2", r.stdout)
        self.assertIn("b.txt:1", r.stdout)
        self.assertNotIn("c.txt", r.stdout)
        self.assertNotIn(TERM_A, r.stdout.lower())

    def test_scan_finds_key_shaped_string_and_key_file(self):
        d = self.tmp / "secretroot"
        d.mkdir(exist_ok=True)
        key = "sk-" + "ant-" + "api03-" + "A1b2C3d4E5f6G7h8I9j0K1l2M3n4"
        (d / "config.txt").write_text("key=" + key + "\n", encoding="utf-8")
        (d / ("claude-" + "api.txt")).write_text("never opened\n", encoding="utf-8")
        (d / "fixture.txt").write_text("key=" + key + "-fake\n", encoding="utf-8")
        r = self.run_tool("scan", "--root", str(d))
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("config.txt:1", r.stdout)
        self.assertIn("credential file", r.stdout)
        self.assertNotIn("fixture.txt", r.stdout)
        self.assertNotIn(key, r.stdout)

    def test_repository_scan_is_clean(self):
        r = self.run_tool("scan")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
