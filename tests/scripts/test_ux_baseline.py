"""MG-314: negative tests for scripts/ux_baseline.py (written before the harness and the committed baseline).

A synthetic baseline is built from the MG-303 plan tables (so it agrees with them by construction) and must verify
cleanly; each test then mutates one aspect and expects a named DEFECT. When the committed baseline exists it must
verify too. No Qt, no network; the studio harness itself is exercised by CTest ux.usability_baseline.
"""
import copy
import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "scripts" / "ux_baseline.py"
spec = importlib.util.spec_from_file_location("ux_baseline", SCRIPT)
UB = importlib.util.module_from_spec(spec)
spec.loader.exec_module(UB)

TASKS_TEXT = UB.TASKS.read_text(encoding="utf-8")
INVENTORY = json.loads(UB.INVENTORY.read_text(encoding="utf-8"))
GESTURE = {"menu": "PBB", "button": "PBB", "selection": "PBB", "dialog": "PBB", "shortcut": "KK", "typing": "KKKK", "view": ""}


def synthetic_raw(runs=3):
    plans = []
    mg = UB.mg303_plans(TASKS_TEXT)
    text = TASKS_TEXT.replace("\r\n", "\n")
    doc = UB.TA.parse(text)
    for n, j in sorted(doc["journeys"].items()):
        for level in UB.LEVELS:
            steps = []
            for row, e in zip(j[level], mg[f"J{n}/{level}"]):
                g = GESTURE[row[3]]
                counts = {"steps": 1, "primary": int(e["primary"]), "clicks": g.count("P"), "points": g.count("P"),
                          "button_presses": g.count("B"), "command_keys": 1 if row[3] == "shortcut" else 0,
                          "text_keys": len(g) if row[3] == "typing" else 0, "klm_keys": g.count("K"), "dialogs": 0}
                steps.append({"id": e["id"], "refs": e["refs"], "method": row[3], "primary": e["primary"], "counts": counts,
                              "gestures": g, "discoverability": {"visible": True, "via_menu": row[3] == "menu",
                                                                 "hidden": False, "accessible_name": True, "shortcut": False},
                              "assist": ""})
            totals = {f: sum(s["counts"][f] for s in steps) for f in UB.COUNT_FIELDS}
            plans.append({"journey": f"J{n}", "level": level, "outcome": "not_possible" if n == 4 else "completed",
                          "evidence": "synthetic", "steps": steps, "totals": totals, "assists": 0, "errors": [],
                          "elapsed_ms": [100.0 + k for k in range(runs)], "setup_ms": [50.0] * runs})
    probes = [{"id": p, "action": "synthetic", "observed": "synthetic", "reproduced": True} for p in UB.PROBES]
    env = {"qt_version": "6.x", "platform": "offscreen", "compiler": "MSVC", "build_type": "Release", "cpu": "test cpu",
           "logical_cores": 8, "os": "Windows"}
    return {"tool": "ux_baseline", "schema": 1, "runs": runs, "environment": env, "plans": plans, "probes": probes}


class UxBaselineCheckTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = synthetic_raw()
        cls.base = UB.build_baseline(cls.raw, "abc1234", "2026-11-30")
        cls.md = UB.render(cls.base)
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg_uxb_"))

    def verify(self, base=None, md=None):
        b = self.base if base is None else base
        return UB.verify(b, self.md if md is None else md, TASKS_TEXT, INVENTORY)

    def assertDefect(self, errs, needle):
        self.assertTrue(errs, "mutation was not detected")
        self.assertTrue(any(needle in e for e in errs), "\n".join(errs))

    def plan(self, base, key):
        return next(p for p in base["plans"] if UB.plan_key(p) == key)

    def test_synthetic_baseline_is_clean(self):
        self.assertEqual(self.verify(), [])

    def test_missing_label_in_json(self):
        b = copy.deepcopy(self.base)
        b["label"] = "measurement"
        self.assertDefect(self.verify(b, UB.render(b)), "DEFECT label")

    def test_missing_label_in_markdown(self):
        md = self.md.replace("utomated measurement - not user research", "utomated run")
        self.assertDefect(self.verify(md=md), "DEFECT label")

    def test_stale_markdown(self):
        self.assertDefect(self.verify(md=self.md.replace("| J1 First song | novice |", "| J1 First song | novice  |")),
                          "DEFECT markdown")

    def test_unknown_inventory_reference(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J2/novice")["steps"][0]["refs"] = ["dock:dockDoesNotExist"]
        self.assertDefect(self.verify(b, UB.render(b)), "unknown inventory reference")

    def test_step_ids_differ_from_mg303(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J6/novice")["steps"].pop()
        errs = self.verify(b, UB.render(b))
        self.assertDefect(errs, "differ from MG-303")

    def test_primary_flag_differs_from_mg303(self):
        b = copy.deepcopy(self.base)
        s = self.plan(b, "J1/novice")["steps"][0]
        s["primary"] = not s["primary"]
        self.assertDefect(self.verify(b, UB.render(b)), "primary flag differs from MG-303")

    def test_primary_total_differs_from_summary(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J3/novice")["totals"]["primary"] += 1
        self.assertDefect(self.verify(b, UB.render(b)), "differs from MG-303 summary")

    def test_totals_not_sum_of_steps(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J5/experienced")["totals"]["clicks"] += 2
        self.assertDefect(self.verify(b, UB.render(b)), "totals.clicks")

    def test_timing_over_ceiling(self):
        b = copy.deepcopy(self.base)
        p = self.plan(b, "J1/novice")
        p["elapsed_ms"][0] = UB.PLAN_RUN_CEILING_MS + 1
        p["timing"] = UB.stats(p["elapsed_ms"])
        self.assertDefect(self.verify(b, UB.render(b)), "ceiling")

    def test_timing_summary_mismatch(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J2/novice")["timing"]["median"] = 1.0
        self.assertDefect(self.verify(b, UB.render(b)), "timing summary")

    def test_klm_mismatch(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J2/novice")["klm"]["seconds"] = 0.1
        self.assertDefect(self.verify(b, UB.render(b)), "KLM")

    def test_script_error_outcome(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J6/experienced")["outcome"] = "script_error"
        self.assertDefect(self.verify(b, UB.render(b)), "outcome 'script_error'")

    def test_missing_environment_field(self):
        b = copy.deepcopy(self.base)
        del b["environment"]["cpu"]
        self.assertDefect(self.verify(b, UB.render(b)), "field 'cpu'")

    def test_missing_probe(self):
        b = copy.deepcopy(self.base)
        b["probes"] = b["probes"][1:]
        self.assertDefect(self.verify(b, UB.render(b)), "DEFECT probe")

    def test_user_path_leak(self):
        b = copy.deepcopy(self.base)
        b["probes"][0]["observed"] = "wrote C:\\Users\\someone\\song.mgproj"
        self.assertDefect(self.verify(b, UB.render(b)), "DEFECT leak")

    def test_targets_table_mismatch(self):
        b = copy.deepcopy(self.base)
        b["targets"][0]["measured_primary"] = 99
        self.assertDefect(self.verify(b, UB.render(b)), "DEFECT targets")

    def test_rerun_count_drift_detected(self):
        raw = copy.deepcopy(self.raw)
        self.plan(raw, "J4/novice")["totals"]["clicks"] += 1
        self.assertDefect(UB.compare(self.base, raw), "clicks")

    def test_rerun_outcome_and_discoverability_drift_detected(self):
        raw = copy.deepcopy(self.raw)
        p = self.plan(raw, "J3/experienced")
        p["outcome"] = "not_possible"
        p["steps"][0]["discoverability"]["hidden"] = True
        errs = UB.compare(self.base, raw)
        self.assertDefect(errs, "outcome")
        self.assertDefect(errs, "discoverability")

    def test_rerun_probe_drift_detected(self):
        raw = copy.deepcopy(self.raw)
        raw["probes"][2]["reproduced"] = False
        self.assertDefect(UB.compare(self.base, raw), "DEFECT probe")

    def test_rerun_timing_below_ceiling_is_not_a_defect(self):
        raw = copy.deepcopy(self.raw)
        for p in raw["plans"]:
            p["elapsed_ms"] = [ms * 5 for ms in p["elapsed_ms"]]
        self.assertEqual(UB.compare(self.base, raw), [])

    def test_cli_verify_reports_defect(self):
        b = copy.deepcopy(self.base)
        self.plan(b, "J1/experienced")["totals"]["dialogs"] += 1
        j, m = self.tmp / "b.json", self.tmp / "b.md"
        j.write_text(json.dumps(b), encoding="utf-8")
        m.write_text(UB.render(b), encoding="utf-8", newline="\n")
        r = subprocess.run([sys.executable, "-I", str(SCRIPT), "verify", "--json", str(j), "--md", str(m)], cwd=ROOT,
                           capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("DEFECT", r.stdout)

    def test_committed_baseline_verifies(self):
        self.assertTrue(UB.JSON_PATH.exists(), "docs/lab/engineering/rounds/round3/ux/usability-baseline.json is not committed yet")
        base = json.loads(UB.JSON_PATH.read_text(encoding="utf-8"))
        md = UB.MD_PATH.read_text(encoding="utf-8")
        self.assertEqual(UB.verify(base, md, TASKS_TEXT, INVENTORY), [])
        self.assertEqual(base["label"], UB.LABEL)


if __name__ == "__main__":
    unittest.main(verbosity=2)
