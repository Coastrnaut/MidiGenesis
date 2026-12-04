"""MG-652 governance.r6_ledger_lint: reopens carry reasons, attempts carry gate run ids, start times are recorded."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402

sys.path.insert(0, str(P.SCRIPTS))
import speckit_feature as SF  # noqa: E402


def feat(fid, state="pass", **over):
    return P.feature(fid, f"specs/{fid[3:]}-planted-{fid.lower()}", state=state, rev="0" * 40 if state == "pass" else None,
                     **over)


class Lint(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg652-lint-"))

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def lint(self, before, after, *extra):
        b, a = self.tmp / "before.json", self.tmp / "after.json"
        b.write_text(json.dumps({"features": before}), encoding="utf-8")
        a.write_text(json.dumps({"features": after}), encoding="utf-8")
        env = dict(os.environ, MG_LEDGER_PATH=str(a))
        return subprocess.run([sys.executable, "-I", str(P.SCRIPTS / "ledger.py"), "lint", "--before", str(b),
                               "--no-frozen", *extra], cwd=P.ROOT, env=env, capture_output=True, text=True)

    def test_reopen_without_reason_reported(self):
        r = self.lint([feat("MG-500"), feat("MG-501")],
                      [feat("MG-500", state="pending"), feat("MG-501", state="in_progress", notes=[])])
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("REOPEN-NO-REASON MG-500", r.stdout)
        self.assertIn("REOPEN-NO-REASON MG-501", r.stdout)

    def test_reopen_with_reason_accepted(self):
        old = feat("MG-500", notes=["earlier note"])
        new = feat("MG-500", state="pending",
                   notes=["earlier note", "owner reopen 2026-12-04T00:00:00+00:00 (pass -> pending): chord_snap addendum"])
        r = self.lint([old], [new])
        self.assertEqual(r.returncode, 0, r.stdout)
        # an old note alone is no reason
        r = self.lint([old], [feat("MG-500", state="pending", notes=["earlier note"])])
        self.assertEqual(r.returncode, 1)

    def test_attempt_without_gate_run_id(self):
        old = feat("MG-500")
        new = feat("MG-500", attempts=2)
        r = self.lint([old], [new])
        self.assertEqual(r.returncode, 1)
        self.assertIn("ATTEMPT-NO-GATE MG-500", r.stdout)
        new["checks"] = old["checks"] + [{"name": "test-release", "run_id": "20261204T010000Z", "exit_code": 0}]
        self.assertEqual(self.lint([old], [new]).returncode, 0)

    def test_round6_started_feature_without_start(self):
        r = self.lint([feat("MG-660", state="pending")], [feat("MG-660", state="in_progress")])
        self.assertEqual(r.returncode, 1)
        self.assertIn("NO-START MG-660", r.stdout)
        r = self.lint([feat("MG-660", state="pending")], [feat("MG-660", state="in_progress", started_utc="2026-12-04T00:00:00+00:00")])
        self.assertEqual(r.returncode, 0)
        r = self.lint([feat("MG-500", state="pending")], [feat("MG-500", state="in_progress")])  # before Round 6
        self.assertEqual(r.returncode, 0)
        # a record that already left pending in the earlier ledger is not reported again (started before the tooling)
        r = self.lint([feat("MG-660", state="in_progress")], [feat("MG-660", state="pass")])
        self.assertEqual(r.returncode, 0, r.stdout)
        r = self.lint([], [feat("MG-661", state="in_progress")])  # a new record that is already past pending
        self.assertEqual(r.returncode, 1)
        self.assertIn("NO-START MG-661", r.stdout)

    def test_unreadable_before_is_usage_error(self):
        env = dict(os.environ)
        r = subprocess.run([sys.executable, "-I", str(P.SCRIPTS / "ledger.py"), "lint", "--before", str(self.tmp / "nope.json")],
                           cwd=P.ROOT, env=env, capture_output=True, text=True)
        self.assertEqual(r.returncode, 2)

    def test_repository_ledger_lint_with_frozen_part(self):
        r = subprocess.run([sys.executable, "-I", str(P.SCRIPTS / "ledger.py"), "lint", "--before",
                            str(P.ROOT / ".autonomy" / "ledger.json")], cwd=P.ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("ledger lint: OK", r.stdout)


class StartRecord(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg652-start-"))

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def test_first_bind_wins(self):
        d = self.tmp / "specs" / "699-mg-699-x"
        v1 = SF.write_started(d, "MG-699")
        self.assertTrue(v1)
        rec = json.loads((d / "started.json").read_text(encoding="utf-8"))
        self.assertEqual(rec, {"id": "MG-699", "started_utc": v1})
        self.assertEqual(SF.write_started(d, "MG-699", "2030-01-01T00:00:00+00:00"), v1)
        self.assertEqual(json.loads((d / "started.json").read_text(encoding="utf-8"))["started_utc"], v1)

    def test_existing_ledger_value_used(self):
        d = self.tmp / "s"
        self.assertEqual(SF.write_started(d, "MG-699", "2026-12-01T00:00:00+00:00"), "2026-12-01T00:00:00+00:00")

    def test_ledger_copies_bind_time_into_null_record(self):
        import inspect
        import ledger as L
        saved = L.ROOT
        try:
            L.ROOT = self.tmp
            SF.write_started(self.tmp / "specs" / "699-mg-699-x", "MG-699", "2026-12-02T03:04:05+00:00")
            f = {"id": "MG-699", "spec_path": "specs/699-mg-699-x", "started_utc": None}
            L.fill_started(f)
            self.assertEqual(f["started_utc"], "2026-12-02T03:04:05+00:00")
            g = dict(f, started_utc="2026-12-01T00:00:00+00:00")
            L.fill_started(g)  # an existing value is never overwritten
            self.assertEqual(g["started_utc"], "2026-12-01T00:00:00+00:00")
            h = {"id": "MG-698", "spec_path": "specs/none", "started_utc": None}
            L.fill_started(h)
            self.assertIsNone(h["started_utc"])
        finally:
            L.ROOT = saved
        # the lead's writes (set, record) fill the start time before saving
        self.assertIn("fill_started(f)", inspect.getsource(L.cmd_set))
        self.assertIn("fill_started(f)", inspect.getsource(L.cmd_record))


if __name__ == "__main__":
    unittest.main()
