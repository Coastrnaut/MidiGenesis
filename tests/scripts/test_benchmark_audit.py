"""MG-141: audit statistics over the frozen round-1 baseline (written before scripts/benchmark_audit.py)."""
import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "benchmark_audit.py"


def load_audit():
    spec = importlib.util.spec_from_file_location("benchmark_audit", TOOL)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def synthetic():
    songs = []
    for i in range(10):
        a = i / 10
        songs.append({"preset": f"p{i % 2}", "seed": i, "metrics": {
            "x.a": f"{a:.6f}", "x.b": f"{2 * a + 0.01:.6f}",          # perfectly correlated with x.a
            "x.c": f"{(i * 7 % 10) / 10:.6f}",                          # weakly related
            "x.k": "0.500000",                                          # constant
            "x.u": "unknown" if i < 4 else f"{a:.6f}"}})                # only 6 jointly known values
    strategies = [
        {"id": "s1", "role": "lead", "notes": 8, "pc_hist": [4, 0, 2, 0, 2, 0, 0, 0, 0, 0, 0, 0], "ioi_hist": [0, 0, 0, 8, 0, 0, 0, 0]},
        {"id": "s2", "role": "lead", "notes": 8, "pc_hist": [4, 0, 2, 0, 2, 0, 0, 0, 0, 0, 0, 0], "ioi_hist": [0, 0, 0, 8, 0, 0, 0, 0]},
        {"id": "s3", "role": "lead", "notes": 8, "pc_hist": [0, 0, 0, 0, 0, 0, 0, 4, 0, 4, 0, 0], "ioi_hist": [8, 0, 0, 0, 0, 0, 0, 0]},
        {"id": "s4", "role": "bass", "notes": 8, "pc_hist": [4, 0, 2, 0, 2, 0, 0, 0, 0, 0, 0, 0], "ioi_hist": [0, 0, 0, 8, 0, 0, 0, 0]},
        {"id": "s5", "role": "lead", "notes": 0, "pc_hist": [0] * 12, "ioi_hist": [0] * 8},
    ]
    return {"schema": "midigenesis.benchmark-baseline", "version": 1, "metric_ids": ["x.a", "x.b", "x.c", "x.k", "x.u"],
            "metric_categories": {"x.a": "harmony", "x.b": "harmony", "x.c": "rhythm", "x.k": "form", "x.u": "melody"},
            "songs": songs, "reference": songs[0], "strategies": strategies}


class BenchmarkAuditTest(unittest.TestCase):
    def setUp(self):
        self.m = load_audit()
        self.data = synthetic()

    def test_pearson(self):
        self.assertAlmostEqual(self.m.pearson([1, 2, 3, 4], [2, 4, 6, 8]), 1.0, places=9)
        self.assertAlmostEqual(self.m.pearson([1, 2, 3, 4], [8, 6, 4, 2]), -1.0, places=9)
        self.assertIsNone(self.m.pearson([1, 1, 1], [1, 2, 3]))  # zero variance

    def test_redundancy_and_constant_and_insufficient(self):
        red = self.m.metric_redundancy(self.data)
        pairs = {(r["a"], r["b"]) for r in red["redundant"]}
        self.assertIn(("x.a", "x.b"), pairs)
        self.assertNotIn(("x.a", "x.c"), pairs)
        self.assertIn("x.k", red["constant"])
        self.assertTrue(any({r["a"], r["b"]} == {"x.a", "x.u"} for r in red["insufficient"]))

    def test_near_duplicate_strategies_same_role_only(self):
        nd = self.m.near_duplicates(self.data)
        ids = {(d["a"], d["b"]) for d in nd["pairs"]}
        self.assertIn(("s1", "s2"), ids)
        self.assertNotIn(("s1", "s3"), ids)
        self.assertFalse(any("s4" in p for p in ids))  # different role
        self.assertEqual(nd["empty"], ["s5"])

    def test_render_deterministic_and_stale_check(self):
        with tempfile.TemporaryDirectory() as t:
            data = Path(t) / "b.json"
            out = Path(t) / "a.md"
            data.write_text(json.dumps(self.data), encoding="utf-8")
            base = [sys.executable, "-I", str(TOOL), "--data", str(data), "--out", str(out)]
            self.assertEqual(subprocess.run(base, capture_output=True).returncode, 0)
            first = out.read_text(encoding="utf-8")
            self.assertEqual(subprocess.run(base, capture_output=True).returncode, 0)
            self.assertEqual(out.read_text(encoding="utf-8"), first)
            self.assertIn("Known gaps", first)
            self.assertEqual(subprocess.run(base + ["--check-stale"], capture_output=True).returncode, 0)
            out.write_text(first + "edited", encoding="utf-8")
            self.assertEqual(subprocess.run(base + ["--check-stale"], capture_output=True).returncode, 1)


if __name__ == "__main__":
    unittest.main()
