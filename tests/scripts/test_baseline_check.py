"""MG-137: the baseline-integrity check detects every tested change to round-1 history (written before the checker)."""
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "baseline_check.py"
sys.path.insert(0, str(ROOT / "scripts"))
import baseline_check  # noqa: E402


class BaselineCheckTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg_baseline_"))
        # Evidence root copy: the ledger, the baseline folder (digest, reconciliation) and every evidence file the
        # historical records cite, so mutations never touch the repo. The checker reads nothing else; copying only
        # these (about 180 files instead of all of .autonomy) keeps the per-case copies cheap (RP-172 E).
        src, dst = ROOT / ".autonomy", cls.tmp / ".autonomy"
        dst.mkdir(parents=True)
        shutil.copy2(src / "ledger.json", dst / "ledger.json")
        shutil.copytree(src / "baseline", dst / "baseline")
        led = json.loads((src / "ledger.json").read_text(encoding="utf-8"))
        hist = set(baseline_check.HIST)
        for rec in led["features"]:
            if rec["id"] not in hist:
                continue
            for rel, _ in baseline_check.evidence_items(rec):
                if not rel or not (ROOT / rel).is_file():
                    continue  # a missing cited file stays missing in the copy, exactly as with a full copy
                out = cls.tmp / rel
                out.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(ROOT / rel, out)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="case_", dir=self.tmp))
        shutil.copytree(self.tmp / ".autonomy", self.root / ".autonomy")
        self.ledger = self.root / ".autonomy" / "ledger.json"
        self.d = json.loads(self.ledger.read_text(encoding="utf-8"))

    def run_check(self):
        return subprocess.run([sys.executable, "-I", str(TOOL), "check", "--root", str(self.root), "--no-git"],
                              cwd=ROOT, capture_output=True, text=True, timeout=120)

    def save(self):
        self.ledger.write_text(json.dumps(self.d, indent=2), encoding="utf-8")

    def rec(self, fid):
        return next(f for f in self.d["features"] if f["id"] == fid)

    def first_log(self, fid):
        return self.root / self.rec(fid)["checks"][0]["log"]

    def assertFails(self, needle):
        r = self.run_check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(needle, r.stdout)

    def test_clean_copy_passes(self):
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("136/136 historical records unchanged", r.stdout)

    def test_changed_state(self):
        self.rec("MG-050")["state"] = "blocked"
        self.save()
        self.assertFails("HISTORY MG-050")

    def test_changed_check(self):
        self.rec("MG-077")["checks"][0]["exit_code"] = 3
        self.save()
        self.assertFails("HISTORY MG-077")

    def test_removed_record(self):
        self.d["features"] = [f for f in self.d["features"] if f["id"] != "MG-012"]
        self.save()
        self.assertFails("MG-012")

    def test_inserted_record(self):
        extra = dict(self.rec("MG-020"))
        extra["id"] = "MG-020"  # duplicate id inserted among the historical range
        idx = next(i for i, f in enumerate(self.d["features"]) if f["id"] == "MG-021")
        self.d["features"].insert(idx, extra)
        self.save()
        self.assertFails("MG-020")

    def test_altered_evidence_byte(self):
        p = self.first_log("MG-099")
        b = bytearray(p.read_bytes())
        b[len(b) // 2] ^= 0x01
        p.write_bytes(bytes(b))
        self.assertFails("EVIDENCE-HASH")

    def test_truncated_evidence(self):
        p = self.first_log("MG-123")
        p.write_bytes(p.read_bytes()[:10])
        self.assertFails("EVIDENCE-HASH")

    def test_deleted_evidence(self):
        self.first_log("MG-001").unlink()
        self.assertFails("EVIDENCE-MISSING")

    # ---- convergence tasks T012..T014 ----
    def test_digest_snapshot_mismatch(self):
        dp = self.root / ".autonomy" / "baseline" / "round1-records.json"
        dig = json.loads(dp.read_text(encoding="utf-8"))
        dig["snapshot"] = "0" * 40
        dp.write_text(json.dumps(dig), encoding="utf-8")
        self.assertFails("DIGEST snapshot")

    def test_tampered_digest_value(self):
        dp = self.root / ".autonomy" / "baseline" / "round1-records.json"
        dig = json.loads(dp.read_text(encoding="utf-8"))
        dig["records"]["MG-007"] = "f" * 64
        dp.write_text(json.dumps(dig), encoding="utf-8")
        self.assertFails("HISTORY MG-007")

    def test_stale_report_detected(self):
        (self.root / "docs").mkdir(exist_ok=True)
        tool = [sys.executable, "-I", str(TOOL), "report", "--root", str(self.root)]
        self.assertEqual(subprocess.run(tool, cwd=ROOT, capture_output=True).returncode, 0)
        self.assertEqual(subprocess.run(tool + ["--check-stale"], cwd=ROOT, capture_output=True).returncode, 0)
        md = self.root / "docs" / "lab" / "engineering" / "rounds" / "round2" / "baseline.md"
        md.write_text(md.read_text(encoding="utf-8") + "edited by test", encoding="utf-8")
        r = subprocess.run(tool + ["--check-stale"], cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("STALE", r.stdout)

    def test_freeze_refuses_overwrite(self):
        dp = self.root / ".autonomy" / "baseline" / "round1-records.json"
        before = dp.read_bytes()
        r = subprocess.run([sys.executable, "-I", str(TOOL), "freeze", "--root", str(self.root)], cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 2, r.stdout)
        self.assertIn("refusing to overwrite", r.stdout)
        self.assertEqual(dp.read_bytes(), before)


if __name__ == "__main__":
    unittest.main()
