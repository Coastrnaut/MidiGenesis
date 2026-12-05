"""MG-006 acceptance: validator rejects skipped dependency, fake pass, stale source and missing evidence."""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "ledger.py"
sys.path.insert(0, str(ROOT / "scripts"))
import ledger as L  # noqa: E402  (MG-611: ROUND4_AMENDMENTS)


def run(ledger: Path, *args: str) -> subprocess.CompletedProcess:
    env = dict(os.environ, MG_LEDGER_PATH=str(ledger))
    return subprocess.run([sys.executable, "-I", str(TOOL), *args], cwd=ROOT, env=env, capture_output=True, text=True)


class LedgerValidatorTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.ledger = self.tmp / "ledger.json"
        shutil.copy(ROOT / ".autonomy" / "ledger.json", self.ledger)
        self.d = json.loads(self.ledger.read_text(encoding="utf-8"))
        for f in self.d["features"]:  # start from a pristine all-pending ledger
            f.update(state="pending", checks=[], evidence=[], source_revision=None, divergence=None, blocker=None)
        self.head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
        # A private log per test process and case: parallel runs never delete each other's evidence file.
        self.log = ROOT / ".autonomy" / "evidence" / f"_selftest-{os.getpid()}-{uuid.uuid4().hex[:8]}.log"
        self.log.parent.mkdir(parents=True, exist_ok=True)
        self.log.write_bytes(b"selftest evidence\n")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)
        self.log.unlink(missing_ok=True)

    def write(self):
        self.ledger.write_text(json.dumps(self.d), encoding="utf-8")

    def good_check(self, **over):
        c = {"name": "test-debug", "command": "ctest", "exit_code": 0, "log": self.log.relative_to(ROOT).as_posix(),
             "log_sha256": hashlib.sha256(self.log.read_bytes()).hexdigest(), "kind": "native-windows"}
        c.update(over)
        return c

    def make_pass(self, idx, **over):
        f = self.d["features"][idx]
        f.update(state="pass", checks=[self.good_check()], source_revision=self.head)
        f.update(over)
        return f

    def validate(self):
        self.write()
        return run(self.ledger, "validate")

    def test_pristine_valid(self):
        self.assertEqual(self.validate().returncode, 0)

    def test_valid_pass_chain(self):
        self.make_pass(0)
        self.make_pass(1)
        r = self.validate()
        self.assertEqual(r.returncode, 0, r.stdout)

    def test_rejects_skipped_dependency(self):
        self.make_pass(1)  # MG-002 pass while MG-001 pending
        r = self.validate()
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("skipped dependency", r.stdout)

    def test_divergence_note_allows_independent_work(self):
        self.d["features"][0].update(state="blocked", blocker="tool missing")
        self.make_pass(1, divergence="independent of MG-001 build output")
        self.assertEqual(self.validate().returncode, 0)

    def test_rejects_fake_pass_without_checks(self):
        self.make_pass(0, checks=[])
        self.assertIn("fake pass", self.validate().stdout)

    def test_rejects_mock_only_pass(self):
        self.make_pass(0, checks=[self.good_check(kind="mock")])
        self.assertIn("mock-only", self.validate().stdout)

    def test_rejects_failed_check(self):
        self.make_pass(0, checks=[self.good_check(exit_code=1)])
        self.assertIn("exit_code 1", self.validate().stdout)

    def test_rejects_missing_evidence(self):
        # Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); an absent log is info, an empty one a defect.
        self.make_pass(0, checks=[self.good_check(log=".autonomy/evidence/nope.log")])
        r = self.validate()
        self.assertIn("local evidence not available", r.stdout)
        self.assertNotIn("missing evidence", r.stdout)
        self.make_pass(0, checks=[self.good_check(log="")])
        self.assertIn("missing evidence", self.validate().stdout)

    def test_rejects_tampered_evidence(self):
        self.make_pass(0, checks=[self.good_check(log_sha256="0" * 64)])
        self.assertIn("hash mismatch", self.validate().stdout)

    def test_rejects_stale_or_unknown_source(self):
        r2 = next(i for i, f in enumerate(self.d["features"]) if f["id"] == "MG-137")
        self.make_pass(r2, source_revision="1234567890abcdef1234567890abcdef12345678")
        self.assertIn("does not exist", self.validate().stdout)

    def test_rejects_blocked_without_blocker(self):
        self.d["features"][3]["state"] = "blocked"
        self.assertIn("requires blocker", self.validate().stdout)

    def test_rejects_real_validation_pass_with_mock(self):
        f = self.d["features"][62]  # MG-063 has a real-validation sub-gate
        f["real_validation"].update(state="pass", evidence=[{"kind": "mock"}])
        self.assertIn("real_validation pass requires", self.validate().stdout)

    def test_real_updated_evidence_replaces_same_path_entry(self):
        # 2026-12-02: re-recording an updated evidence file keeps one entry per path whose digest matches the file.
        f = self.d["features"][62]  # MG-063 has a real-validation sub-gate
        f["real_validation"]["evidence"] = [{"kind": "real-model", "path": self.log.relative_to(ROOT).as_posix(), "sha256": "0" * 64}]
        self.write()
        r = run(self.ledger, "real", f["id"], "pending", "--kind", "real-model", "--evidence", str(self.log))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        got = next(x for x in json.loads(self.ledger.read_text(encoding="utf-8"))["features"] if x["id"] == f["id"])
        ev = got["real_validation"]["evidence"]
        self.assertEqual(len(ev), 1, ev)
        self.assertEqual(ev[0]["sha256"], hashlib.sha256(self.log.read_bytes()).hexdigest())

    def test_rejects_missing_ids(self):
        # MG-611: dropping the trailing owner-amendment record is a valid "planned, not appended" state, so drop the
        # record before the last one (a gap) instead.
        last = self.d["features"][-1]["id"]
        del self.d["features"][-2]
        self.assertIn(f"MG-001..{last}", self.validate().stdout)

    def test_round3_dependency_and_new_pending_ids(self):
        ids = [f["id"] for f in self.d["features"]]
        # MG-582: 581 records before the lead's `extend --round 4`, 610 after (the round4 block declares it)
        # MG-611: plus the Round 4 owner amendments appended with `amend-round4`
        amended = sum(1 for a in L.ROUND4_AMENDMENTS if a in ids) if "round4" in self.d else 0
        last = (610 if "round4" in self.d else 581) + amended
        if "round5" in self.d:  # MG-612: the Round 5 extension appends MG-612..MG-643 after the amendments
            last = 643
        if "round6" in self.d:  # MG-644: the Round 6 extension appends MG-644..MG-827
            last = 827 + sum(1 for a in L.ROUND6_AMENDMENTS if a in ids)  # plus the amendment rp178 (amend-round6)
        self.assertEqual(ids, [f"MG-{i:03d}" for i in range(1, last + 1)])
        self.assertEqual(self.d["features"][301]["predecessors"], ["MG-301"])
        self.d["features"][301]["predecessors"] = ["MG-300"]
        self.assertIn("differ from plan", self.validate().stdout)

    def test_set_refuses_and_preserves_state(self):
        self.write()
        r = run(self.ledger, "set", "MG-005", "pass")
        self.assertNotEqual(r.returncode, 0)
        self.assertEqual(json.loads(self.ledger.read_text(encoding="utf-8"))["features"][4]["state"], "pending")
    def test_set_refuses_reopening_a_passed_feature(self):
        self.make_pass(0)
        self.write()
        r = run(self.ledger, "set", "MG-001", "in_progress")
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("new MG ID or the next round", r.stdout)
        self.assertEqual(json.loads(self.ledger.read_text(encoding="utf-8"))["features"][0]["state"], "pass")

    def test_set_reopen_owner_override_records_reason(self):
        self.make_pass(0)
        self.write()
        r = run(self.ledger, "set", "MG-001", "failed", "--blocker", "owner found a regression",
                "--reopen-owner", "owner: regression found in listening")
        self.assertEqual(r.returncode, 0, r.stdout)
        f = json.loads(self.ledger.read_text(encoding="utf-8"))["features"][0]
        self.assertEqual(f["state"], "failed")
        self.assertTrue(any("owner reopen" in n and "regression found in listening" in n for n in f.get("notes", [])))

    def test_set_reopen_owner_requires_a_reason(self):
        self.make_pass(0)
        self.write()
        r = run(self.ledger, "set", "MG-001", "pending", "--reopen-owner", "  ")
        self.assertNotEqual(r.returncode, 0)
        self.assertEqual(json.loads(self.ledger.read_text(encoding="utf-8"))["features"][0]["state"], "pass")


if __name__ == "__main__":
    unittest.main(verbosity=2)
