"""Synthetic tests for paired_analysis.py: planted 2x2 tables, duplicate attempts (G2), provider refusals (G3),
cap stops (G4), a line cut, an empty arm and every T1b verdict branch. No real run output is read.

Run: python -I test_paired_analysis.py
"""
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import paired_analysis as pa  # noqa: E402
from newcombe import paired_interval  # noqa: E402

ERR = {"fail": "response.tool_input", "ll": "tool.loop_limit", "inv": "bench.real.invalid_plan: mgl.sem.unknown_reference x",
       "refused": "provider.http: Your credit balance is too low", "cap": "budget.cost"}


def cell(arm, prompt, seed, outcome, usd=0.3):
    """One synthetic cell record; 'refused' has 0 tokens, every other outcome reached the model."""
    rec = {"arm": arm, "prompt": prompt, "seed": seed, "status": "ok" if outcome == "ok" else "failed",
           "repairs": 0, "requests": 0 if outcome == "refused" else 2, "tool_calls": 0 if outcome == "refused" else 3,
           "usd": 0.0 if outcome == "refused" else usd, "input_tokens": 0 if outcome == "refused" else 900,
           "output_tokens": 0 if outcome == "refused" else 400, "outcomes": {"planted_metric": 1.0}}
    if outcome != "ok":
        rec["error"] = ERR[outcome]
    return rec


def write(path, recs):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.writelines(json.dumps(r) + "\n" for r in recs)
    return path


def medium_plan(binding=False):
    """idx 0..59: (prompt, seed, outcome @12, outcome @6); seed 4 = idx 0..29, seed 5 = idx 30..59."""
    plan = []
    for i in range(60):
        p, s = "P%03d" % (i % 30 + 1), 4 if i < 30 else 5
        if i < 20: o = ("ok", "ok")                                   # e = 20
        elif i < 32: o = ("ok", "inv")                                # f = 12
        elif i < 34: o = ("ll", "ok")                                 # g = 2, two loop_limit @12
        elif i < 50: o = ("ll" if binding and i == 34 else "fail", "ll")  # h = 16
        elif i < 55: o = ("refused", "ok")                            # excluded; sensitivity g += 5
        elif i < 58: o = ("ok", "cap")                                # excluded; sensitivity f += 3
        else: o = (None, "ok")                                        # L3 cut: missing pairs
        plan.append((p, s) + o)
    return plan


def t1b_files(root, binding=False, high=None):
    """Write L1-L6. high: None = L6 present but empty (empty arm); else list of (o12, o6) for 30 prompts."""
    lines = {n: [] for n in pa.T1B_LINES}
    for i, (p, s, o12, o6) in enumerate(medium_plan(binding)):
        l12, l6 = ("L2", "L1") if s == 4 else ("L3", "L4")
        if o12 == "refused":  # attempt 1 billing refusal, attempt 2 refused too (all keys): final refused
            lines[l12] += [cell("claude-tools", p, s, "refused"), cell("claude-tools", p, s, "refused")]
        elif o12 is not None:
            if i == 3:  # a 0-token billing refusal rerun as attempt 2
                lines[l12].append(cell("claude-tools", p, s, "refused"))
            lines[l12].append(cell("claude-tools", p, s, o12))
        if i == 40:
            lines[l6].append(cell("claude-tools", p, s, "refused"))
        lines[l6].append(cell("claude-tools", p, s, o6))
        if i == 10:  # a later 0-token attempt never replaces one that reached the model
            lines[l6].append(cell("claude-tools", p, s, "refused"))
    lines["L1"].append(cell("claude-tools", "P001", 5, "ok"))  # out of protocol (seed 5 on L1)
    for j in range(30):
        p = "P%03d" % (j + 1)
        o12, o6 = high[j] if high else (None, "ok")
        lines["L5"].append(cell("claude-tools", p, 4, o6))
        if o12:
            lines["L6"].append(cell("claude-tools", p, 4, o12))
    return ["%s=%s" % (n, write(os.path.join(root, n, "cells.jsonl"), recs)) for n, recs in lines.items()]


def run(study, specs, extra=()):
    with tempfile.TemporaryDirectory() as out:
        args = [study] + [x for s in specs for x in ("--line", s)] + list(extra)
        res = pa.main(args + ["--md", os.path.join(out, "r.md"), "--json", os.path.join(out, "r.json")])
        with open(os.path.join(out, "r.md"), encoding="utf-8") as fh:
            md = fh.read()
        with open(os.path.join(out, "r.json"), encoding="utf-8") as fh:
            js = json.load(fh)
    return res, md, js


BILLED = ["--billed", "L1=5", "--billed", "L4=5", "--billed", "L2=6", "--billed", "L3=6"]


class T1b(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name

    def tearDown(self):
        self.tmp.cleanup()

    def test_planted_tables_and_default_change(self):
        res, md, js = run("t1b", t1b_files(self.root), BILLED)
        m = res["medium"]
        self.assertEqual(m["primary"], [20, 12, 2, 16])
        self.assertEqual(m["sensitivity"], [20, 15, 7, 16])
        self.assertEqual(len(m["excluded"]), 8)
        self.assertEqual(len(m["missing"]), 2)
        want = paired_interval(20, 12, 2, 16, level=0.90, method=10)
        self.assertAlmostEqual(m["primary_m10"]["lower"], want["lower"], places=12)
        self.assertAlmostEqual(m["primary_m10"]["estimate"], 0.2, places=12)
        self.assertAlmostEqual(m["primary_m8"]["lower"], paired_interval(20, 12, 2, 16, level=0.90, method=8)["lower"], places=12)
        a = res["rules"]["a"]
        self.assertEqual((a["run_12"], a["threshold"], a["loop_limit_12"], a["holds"]), (53, 2, 2, True))
        c = res["rules"]["c"]
        self.assertEqual((c["at_12"]["ok"], c["at_6"]["ok"]), (35, 29))
        self.assertAlmostEqual(c["ratio"], (12 / 35) / (10 / 29), places=12)
        self.assertEqual(c["at_12"]["source"], "billed (G5)")
        self.assertTrue(res["rules"]["b"]["holds"])
        self.assertEqual(res["verdict"], "12 supports a default change")
        self.assertEqual(res["verdict_extra"], [])
        self.assertIsNone(res["high"]["primary_m10"])  # empty L6: not estimable
        self.assertIsNone(res["high_estimate_below_0"])
        self.assertEqual(len(res["out_of_protocol"]), 1)
        self.assertEqual(res["per_line"]["L2"]["billing_reruns"], 1)
        self.assertEqual(res["per_line"]["L3"]["billing_reruns"], 5)
        self.assertEqual(res["per_line"]["L1"]["ok"], 20)  # idx 10 kept as ok despite the later 0-token record
        self.assertEqual(res["failure_codes"]["bench.real.invalid_plan/mgl.sem.unknown_reference"], {"medium@6": 12})
        self.assertIn("| @6 ok | 20 | 2 | 22 |", md)
        self.assertIn("| @6 failed | 12 | 16 | 28 |", md)
        self.assertEqual(js["verdict"], res["verdict"])

    def test_still_binding(self):
        res, _, _ = run("t1b", t1b_files(self.root, binding=True), BILLED)
        self.assertEqual(res["rules"]["a"]["loop_limit_12"], 3)
        self.assertEqual(res["verdict"], "12 still binding")

    def test_cost_fails_only(self):
        billed = ["--billed", "L1=5", "--billed", "L4=5", "--billed", "L2=8", "--billed", "L3=8"]
        res, md, _ = run("t1b", t1b_files(self.root), billed)
        self.assertFalse(res["rules"]["c"]["holds"])
        self.assertEqual(res["verdict"], "no gain per USD shown at 12")
        self.assertEqual(res["verdict_extra"], ["12 not cost-effective; 9 untested"])
        self.assertIn("12 not cost-effective; 9 untested", md)

    def test_no_billed_cost_not_estimable(self):
        # rulings 45: --billed is the G5 source; cells.jsonl usd is only a labelled sensitivity
        res, md, _ = run("t1b", t1b_files(self.root))
        c = res["rules"]["c"]
        self.assertIsNone(c["ratio"])
        self.assertFalse(c["holds"])
        self.assertEqual(c["at_12"]["note"], "billed USD not given")
        self.assertAlmostEqual(c["sensitivity_cells_usd"]["ratio"], (0.3 * 53 / 35) / (0.3 * 60 / 29), places=12)
        self.assertEqual(res["verdict"], "not estimable at 12: billed USD not given")  # rulings 45 addendum
        self.assertNotIn("12 not cost-effective; 9 untested", res["verdict_extra"])
        partial = ["--billed", "L1=5", "--billed", "L4=5", "--billed", "L2=6"]  # L3 missing
        res, _, _ = run("t1b", t1b_files(self.root), partial)
        self.assertEqual(res["verdict"], "not estimable at 12: billed USD not given")
        self.assertIn("sensitivity, cells.jsonl usd (not G5)", md)

    def test_no_12_cell_reached_model(self):
        # rulings 45: no @12 medium cell reached the model -> "not estimable at 12", not a vacuous pass of (a)
        specs = [s for s in t1b_files(self.root) if s.split("=")[0] in ("L1", "L4")]
        res, md, _ = run("t1b", specs, BILLED)
        self.assertIsNone(res["rules"]["a"]["holds"])
        self.assertEqual(res["verdict"], "not estimable at 12")
        self.assertIn("no @12 medium cell reached the model (0 @12 medium records; lines run: none)", res["verdict_extra"][0])
        l2 = write(os.path.join(self.root, "L2z", "cells.jsonl"),
                   [cell("claude-tools", "P%03d" % (j + 1), 4, "refused") for j in range(30)])
        res, md, _ = run("t1b", specs + ["L2=" + l2], BILLED)
        self.assertEqual(res["rules"]["a"]["run_12"], 0)
        self.assertEqual(res["verdict"], "not estimable at 12")
        self.assertIn("30 @12 medium records; lines run: L2", res["verdict_extra"][0])
        self.assertIn("| (a) loop_limit @12 | <= 0 of 0 run | 0 | not estimable |", md)

    def test_high_replicate_negative(self):
        high = [("ok", "ok")] * 10 + [("fail", "ok")] * 10 + [("fail", "fail")] * 10
        res, _, _ = run("t1b", t1b_files(self.root, high=high), BILLED)
        self.assertEqual(res["high"]["primary"], [10, 0, 10, 10])
        self.assertTrue(res["high_estimate_below_0"])
        self.assertEqual(res["verdict"], "12 supports a default change")
        self.assertEqual(res["verdict_extra"], ["not supported at high effort; the default stays 6"])

    def test_cut_study_lines_not_run(self):
        specs = [s for s in t1b_files(self.root) if s.split("=")[0] in ("L1", "L2")]
        res, md, _ = run("t1b", specs)
        self.assertEqual(res["lines_not_run"], ["L3", "L4", "L5", "L6"])
        self.assertEqual(sum(res["medium"]["primary"]), 30)
        self.assertIn("| L3 | medium | 5 | 12 | not run", md)


def rr_files(root, direct=True):
    recs = []
    for i in range(60):
        p, s = "P%03d" % (i % 30 + 1), 31 if i < 30 else 32
        if i < 30: o = ("ok", "ok")         # e = 30
        elif i < 48: o = ("ok", "inv")      # f = 18
        elif i < 50: o = ("ll", "ok")       # g = 2
        elif i < 58: o = ("fail", "inv")    # h = 8
        else: o = ("ok", "refused")         # excluded
        if i == 5:
            recs.append(cell("claude-tools", p, s, "refused"))
        recs.append(cell("claude-tools", p, s, o[0]))
        if direct:
            recs.append(cell("claude-direct-mgl", p, s, o[1], usd=0.1))
    return "RR-1=" + write(os.path.join(root, "RR-1", "cells.jsonl"), recs)


class RR1(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name

    def tearDown(self):
        self.tmp.cleanup()

    def test_replicated_and_pooled(self):
        res, md, _ = run("rr1", [rr_files(self.root)])
        p = res["pairs"]
        self.assertEqual(p["primary"], [30, 18, 2, 8])
        self.assertEqual(p["sensitivity"], [30, 20, 2, 8])
        self.assertEqual(len(p["excluded"]), 2)
        self.assertEqual(res["verdict"], "T1 replicated")
        self.assertEqual(res["pooled"]["table"], [64, 38, 3, 13])
        self.assertAlmostEqual(res["t1"]["m10"]["lower"], 0.203371, delta=5e-7)
        self.assertAlmostEqual(res["t1"]["m10"]["upper"], 0.422641, delta=5e-7)
        self.assertAlmostEqual(res["t1"]["m8"]["lower"], 0.207473, delta=5e-7)
        self.assertEqual(res["per_arm"]["claude-tools"]["billing_reruns"], 1)
        self.assertEqual(res["per_arm"]["claude-tools"]["loop_limit"], 2)
        self.assertEqual(res["per_arm"]["claude-direct-mgl"]["refused"], 2)
        self.assertIn("**T1 replicated**", md)

    def test_t1_from_cells(self):
        recs = []
        for i, (t, d) in enumerate([("ok", "ok")] * 34 + [("ok", "inv")] * 20 + [("ll", "ok")] + [("fail", "inv")] * 5):
            p, s = "P%03d" % (i % 30 + 1), 2 if i < 30 else 3
            recs += [cell("claude-tools", p, s, t), cell("claude-direct-mgl", p, s, d)]
        t1 = write(os.path.join(self.root, "T1", "cells.jsonl"), recs)
        res, _, _ = run("rr1", [rr_files(self.root)], ["--t1-line", "T1=" + t1])
        self.assertEqual(res["t1"]["table"], [34, 20, 1, 5])
        self.assertAlmostEqual(res["t1"]["m10"]["lower"], 0.203371, delta=5e-7)

    def test_empty_direct_arm(self):
        res, md, _ = run("rr1", [rr_files(self.root, direct=False)])
        self.assertEqual(res["pairs"]["primary"], [0, 0, 0, 0])
        self.assertEqual(len(res["pairs"]["missing"]), 60)
        self.assertIsNone(res["pairs"]["primary_m10"])
        self.assertEqual(res["verdict"], "not replicated")
        self.assertEqual(res["pooled"]["table"], [34, 20, 1, 5])
        self.assertIn("not estimable (n = 0)", md)


class Classify(unittest.TestCase):
    def test_classes(self):
        self.assertEqual(pa.classify(cell("a", "P001", 1, "ok")), "accepted")
        self.assertEqual(pa.classify(cell("a", "P001", 1, "ll")), "failed")
        self.assertEqual(pa.classify(cell("a", "P001", 1, "refused")), "refused")
        self.assertEqual(pa.classify(cell("a", "P001", 1, "cap")), "cap")
        r = cell("a", "P001", 1, "refused")
        r.update(input_tokens=500, error="provider.http 400")  # sent, no answer: still refused (G3)
        self.assertEqual(pa.classify(r), "refused")
        r.update(output_tokens=200, error="provider.timeout")  # failed after an answer: an outcome (G3)
        self.assertEqual(pa.classify(r), "failed")


if __name__ == "__main__":
    unittest.main(verbosity=2)
