"""MG-146: ledger validation rejects fabricated passes, stale evidence, incomplete specs, bad dependency chains
and blocked real-validation sub-gates without an owner action (written before the rules)."""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "ledger.py"
FID = "MG-144"  # round-2 feature whose spec directory is complete; turned into a synthetic pass below


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True).stdout.strip()


class Round2AuditTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_r2audit_"))
        self.ledger = self.tmp / "ledger.json"
        shutil.copy(ROOT / ".autonomy" / "ledger.json", self.ledger)
        self.d = json.loads(self.ledger.read_text(encoding="utf-8"))
        self.f = next(f for f in self.d["features"] if f["id"] == FID)
        # Self-contained fixture: a clean pass at HEAD with one recorded check, its log and its manifest, all
        # private to the temp directory, so the test does not depend on the live ledger state or evidence of the
        # fixture feature.
        head = git("rev-parse", "HEAD")
        log = self.tmp / "test-debug.log"
        log.write_bytes(b"100% tests passed\n")
        step = {"name": "test-debug", "command": "ctest --preset windows-msvc-debug", "exit_code": 0,
                "log": str(log), "log_sha256": hashlib.sha256(log.read_bytes()).hexdigest()}
        self.f.update(state="pass", source_revision=head, divergence=self.f.get("divergence") or "audit selftest fixture",
                      checks=[dict(step, kind="native-windows", run_id="selftest-run", tests=None)])
        # private copies of the spec directory and manifest so defects never touch the repository
        self.spec = self.tmp / "spec"
        shutil.copytree(ROOT / self.f["spec_path"], self.spec)
        self.manifest_path = self.tmp / "manifest.json"
        self.manifest = {"feature": FID, "run_id": "selftest-run", "source_revision": head, "worktree_dirty": False,
                         "kind": "native-windows", "steps": [step]}
        self.save_manifest()
        self.f["spec_path"] = str(self.spec)
        self.f["evidence"] = [str(self.manifest_path)]

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def save_manifest(self):
        self.manifest_path.write_text(json.dumps(self.manifest), encoding="utf-8")

    def run_ledger(self, *args):
        self.ledger.write_text(json.dumps(self.d), encoding="utf-8")
        env = dict(os.environ, MG_LEDGER_PATH=str(self.ledger))
        return subprocess.run([sys.executable, "-I", str(TOOL), *args], cwd=ROOT, env=env, capture_output=True, text=True)

    def assertRejected(self, *needles):
        r = self.run_ledger("validate")
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        for n in needles:
            self.assertIn(n, r.stdout)

    # --- baseline ---
    def test_real_ledger_valid(self):
        env = dict(os.environ)
        env.pop("MG_LEDGER_PATH", None)
        r = subprocess.run([sys.executable, "-I", str(TOOL), "validate"], cwd=ROOT, env=env, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_scratch_copy_valid(self):
        r = self.run_ledger("validate")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    # --- fabricated passes ---
    def test_01_check_not_in_manifest(self):
        self.f["checks"][0]["run_id"] = "invented-run"
        self.assertRejected(FID, "not found in any recorded manifest")

    def test_02_manifest_revision_mismatch(self):
        self.manifest["source_revision"] = git("rev-parse", "HEAD~1")
        self.save_manifest()
        self.assertRejected(FID, "source_revision differs")

    def test_03_dirty_manifest(self):
        self.manifest["worktree_dirty"] = True
        self.save_manifest()
        self.assertRejected(FID, "dirty worktree")

    def test_04_missing_manifest(self):
        # Owner 2026-12-05: .autonomy/evidence/ is local only (not in git). A manifest absent from this checkout is info
        # and its run's checks are not cross-checked; an empty manifest path is still a defect.
        self.f["evidence"] = [str(self.tmp / "nope.json")]
        r = self.run_ledger("validate")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("local evidence not available", r.stdout)
        self.f["evidence"] = [""]
        self.assertRejected(FID, "evidence manifest", "missing")

    # --- stale evidence ---
    def test_05_stale_spec(self):
        real_spec = self.d and next(f for f in json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))["features"] if f["id"] == FID)["spec_path"]
        first = git("log", "--format=%H", "--reverse", "--", f"{real_spec}/spec.md").splitlines()[0]
        older = git("rev-parse", "--verify", "--quiet", f"{first}^")
        if not older:
            # The spec is in the root commit: use the root as the gated revision and any spec.md committed after
            # it as the stale specification.
            older = git("rev-list", "--max-parents=0", "HEAD").splitlines()[0]
            later = [p for p in git("log", "--format=", "--name-only", f"{older}..HEAD", "--", "specs/*/spec.md").splitlines() if p]
            if not later:
                self.skipTest("no spec.md committed after the root commit yet")
            real_spec = str(Path(later[0]).parent).replace("\\", "/")
        self.f["spec_path"] = real_spec
        self.f["source_revision"] = older
        self.manifest["source_revision"] = older
        self.save_manifest()
        self.assertRejected(FID, "stale evidence")

    # --- spec completeness ---
    def test_06_missing_plan(self):
        (self.spec / "plan.md").unlink()
        self.assertRejected(FID, "plan.md")

    def test_07_unchecked_task(self):
        with open(self.spec / "tasks.md", "a", encoding="utf-8") as fh:
            fh.write("\n- [ ] T999 unfinished work\n")
        self.assertRejected(FID, "unchecked", "tasks.md")

    def test_08_unchecked_checklist_item(self):
        cl = next((self.spec / "checklists").glob("*.md"))
        with open(cl, "a", encoding="utf-8") as fh:
            fh.write("\n- [ ] CHK999 unreviewed\n")
        self.assertRejected(FID, "unchecked", cl.name)

    def test_09_open_clarification(self):
        with open(self.spec / "spec.md", "a", encoding="utf-8") as fh:
            fh.write("\n- [NEEDS CLARIFICATION: open question]\n")
        self.assertRejected(FID, "NEEDS CLARIFICATION")

    # --- dependency chain ---
    def test_10_unknown_predecessor(self):
        self.f["predecessors"] = ["MG-999"]
        self.assertRejected(FID, "MG-999", "unknown")

    def test_11_later_predecessor(self):
        self.f["predecessors"] = ["MG-145"]
        self.assertRejected(FID, "MG-145", "not earlier")

    def test_12_predecessor_differs_from_plan(self):
        self.f["predecessors"] = ["MG-140"]
        self.assertRejected(FID, "differ from plan")

    # --- owner review ---
    def test_13_blocked_real_validation_without_note(self):
        g = next(f for f in self.d["features"] if f["id"] == "MG-181")
        g["real_validation"] = {"state": "blocked", "scope": "real Claude and local Qwen run", "evidence": [], "note": None}
        self.assertRejected("MG-181", "owner action")

    def test_removed_id(self):
        # MG-611: a trailing owner-amendment record may be absent ("planned, not appended"), so remove one before it.
        del self.d["features"][-2]
        self.assertRejected("feature IDs must be exactly")

    def test_owner_review_check_and_stale(self):
        env = dict(os.environ)
        env.pop("MG_LEDGER_PATH", None)
        r = subprocess.run([sys.executable, "-I", str(TOOL), "owner-review", "--check"], cwd=ROOT, env=env, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        g = next(f for f in self.d["features"] if f["id"] == "MG-300")
        g.update(state="blocked", blocker="seeded blocker for the staleness test")
        r = self.run_ledger("owner-review", "--check")
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("STALE", r.stdout)
        r = self.run_ledger("owner-review")
        self.assertIn("seeded blocker for the staleness test", r.stdout)


if __name__ == "__main__":
    unittest.main()
