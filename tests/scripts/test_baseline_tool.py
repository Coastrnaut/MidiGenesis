"""MG-141: baseline_tool check detects changed baseline values (written before the tool)."""
import json
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

ROOT = Path(__file__).resolve().parents[2]
TOOL = os.environ.get("MG_BASELINE_TOOL", "")
PROGRAM = os.environ.get("MG_BASELINE_TOOL_PROGRAM", "")  # runner program name: `<runner> NAME check ...`


@unittest.skipUnless(TOOL, "MG_BASELINE_TOOL not set")
class BaselineToolTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_bl_"))
        for rel in ("docs/lab/engineering/benchmarks/round1-baseline.json", "docs/catalog/fixtures.json"):
            (self.tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(ROOT / rel, self.tmp / rel)
        self.path = self.tmp / "docs/lab/engineering/benchmarks/round1-baseline.json"

    def tearDown(self):
        cleanup_temp(self.tmp)

    def check(self):
        return subprocess.run([TOOL, *([PROGRAM] if PROGRAM else []), "check", str(self.tmp)], capture_output=True, text=True, timeout=300)

    def test_unchanged_copy_passes(self):
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_changed_song_hash_and_metric_detected(self):
        d = json.loads(self.path.read_text(encoding="utf-8"))
        d["songs"][3]["midi_sha256"] = "0" * 64
        mid = d["metric_ids"][0]
        d["songs"][5]["metrics"][mid] = "0.999999" if d["songs"][5]["metrics"][mid] != "0.999999" else "0.000001"
        self.path.write_text(json.dumps(d, indent=1), encoding="utf-8")
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("DIFF songs[3].midi_sha256", r.stdout)
        self.assertIn(f"DIFF songs[5].metrics.{mid}", r.stdout)


if __name__ == "__main__":
    unittest.main()
