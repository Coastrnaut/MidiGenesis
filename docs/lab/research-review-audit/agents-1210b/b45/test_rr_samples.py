"""Planted-answer tests for rr_samples.py on synthetic fixtures (make_fixtures.py).

  python -I -B test_rr_samples.py
"""
import json
import os
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_fixtures as fx  # noqa: E402
import rr_samples as rr  # noqa: E402


class Base(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.root = fx.make(cls.tmp.name)
        cls.L = os.path.join(cls.root, "lines")

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def out(self, name):
        return os.path.join(self.root, name)

    def lines(self, *extra, billed=("RR-1=30", "RR-2=8", "RR-4=20")):
        args = ["lines", "--bench", f"RR-1={self.L}/RR-1", "--bench", f"RR-2={self.L}/RR-2",
                "--bench", f"RR-4={self.L}/RR-4", "--rank", f"RR-4={self.L}/RR-4-rank",
                "--aisong", f"RR-3={self.L}/RR", "--aisong", f"RR-5={self.L}/RR",
                "--cells-out", self.out("rr-cells.csv"), "--md", self.out("l.md"), "--json", self.out("l.json")]
        for b in billed:
            args += ["--billed", b]
        return rr.main(args + list(extra))

    def sample(self, res, line):
        return next(s for s in res["samples"] if s["line"] == line)


class Lines(Base):
    def test_arm_a_from_rr1_direct(self):
        res = self.lines()
        s = self.sample(res, "RR-1")
        for k, v in fx.PLANTED["A"].items():
            self.assertEqual(s[k], v, k)
        self.assertEqual(s["arm"], "A")
        self.assertEqual(res["lines"]["RR-1"]["billing_reruns"], fx.PLANTED["RR-1 billing_reruns"])

    def test_rr1_split_folders_are_one_sample(self):
        args = ["--bench", f"RR-1a={self.L}/RR-1a", "--bench", f"RR-1b={self.L}/RR-1b"]
        res = rr.main(["lines"] + args + ["--billed", "RR-1a=10", "--billed", "RR-1b=20",
                                         "--md", self.out("s.md"), "--json", self.out("s.json")])
        s = self.sample(res, "RR-1")
        for k, v in fx.PLANTED["A"].items():
            self.assertEqual(s[k], v, k)
        self.assertAlmostEqual(res["lines"]["RR-1"]["billed_usd"], 30.0)
        self.assertEqual(res["lines"]["RR-1"]["records_ran"], 119)  # P004 s32 direct never written
        self.assertEqual(res["errors"], [])
        self.assertEqual(len(res["lines"]["RR-1"]["segments"]), fx.PLANTED["RR-1 segments"])
        stopped = rr.main(["lines"] + args + ["--cut", "RR-1a", "--md", self.out("s.md"), "--json", self.out("s.json")])
        self.assertTrue(any("RR-1b given" in e for e in stopped["errors"]))

    def test_rr5_shares_parent_with_rr3(self):
        res = self.lines()
        self.assertEqual(res["lines"]["RR-5"]["records_ran"], 30)
        self.assertEqual(res["lines"]["RR-5"]["segments"], [])

    def test_stray_attempt_folder_is_error(self):
        res = rr.main(["lines", "--aisong", f"RR-3={self.L}/stray/RR", "--md", self.out("x.md"), "--json", self.out("x.json")])
        self.assertTrue(any("stray -aN folder" in e and "RR-3-P001-a2" in e for e in res["errors"]))
        self.assertEqual(self.sample(res, "RR-3")["plans_usable"], 1)  # the -a2 folder is neither attempt nor sample

    def test_segment_copy_given_as_line_is_error(self):
        res = rr.main(["lines", "--bench", f"RR-1a={self.L}/RR-1a", "--bench", f"RR-1b={self.L}/RR-1b-seg1-copy",
                       "--md", self.out("y.md"), "--json", self.out("y.json")])
        self.assertTrue(any("segment evidence, not a line" in e for e in res["errors"]))

    def test_arm_b_rr2(self):
        res = self.lines()
        s = self.sample(res, "RR-2")
        for k, v in fx.PLANTED["B"].items():
            self.assertEqual(s[k], v, k)
        self.assertEqual(len(res["lines"]["RR-2"]["out_of_protocol"]), fx.PLANTED["RR-2 out_of_protocol"])

    def test_arm_d_rr4_rank(self):
        res = self.lines()
        s = self.sample(res, "RR-4")
        for k, v in fx.PLANTED["D"].items():
            self.assertEqual(s[k], v, k)
        self.assertEqual(res["lines"]["RR-4"]["cells"].get("pending_rank"), fx.PLANTED["D pending_rank"])
        row = next(r for r in res["rows"] if r["sample"] == "RR-4" and r["brief"] == "P004")
        self.assertEqual(row["seed"], fx.PLANTED["D P004 seed"])

    def test_arm_c_rr3_attempts_routes_tail(self):
        res = self.lines()
        s, info = self.sample(res, "RR-3"), res["lines"]["RR-3"]
        for k, v in fx.PLANTED["RR-3"].items():
            self.assertEqual(s[k], v, k)
        self.assertEqual(info["route"], fx.PLANTED["RR-3 route"])
        self.assertAlmostEqual(info["billed_usd"], fx.PLANTED["RR-3 billed"])
        self.assertEqual(info["billing_reruns"], fx.PLANTED["RR-3 billing_reruns"])
        self.assertEqual([t["brief"] for t in info["tail_alarm"]], fx.PLANTED["RR-3 tail"])
        p2 = next(r for r in res["rows"] if r["sample"] == "RR-3" and r["brief"] == "P002")
        self.assertTrue(p2["plan"].endswith("RR-3-P002"))  # section 62: the final folder is the cell
        self.assertEqual(len(info["segments"]), fx.PLANTED["RR-3 segments"])
        self.assertAlmostEqual(info["segment_copies_billed_usd"], 0.0)

    def test_arm_c_rr5(self):
        res = self.lines()
        s = self.sample(res, "RR-5")
        for k, v in fx.PLANTED["RR-5"].items():
            self.assertEqual(s[k], v, k)
        self.assertAlmostEqual(res["lines"]["RR-5"]["billed_usd"], fx.PLANTED["RR-5 billed"])

    def test_spend_within_cap(self):
        res = self.lines()
        self.assertAlmostEqual(res["spend"]["billed_usd"], fx.PLANTED["total billed"])
        self.assertTrue(res["spend"]["within_cap"])
        self.assertEqual(res["errors"], [])

    def test_spend_over_cap(self):
        res = self.lines(billed=("RR-1=30", "RR-2=8", "RR-4=100"))
        self.assertAlmostEqual(res["spend"]["billed_usd"], 171.0)
        self.assertFalse(res["spend"]["within_cap"])

    def test_missing_billed_is_not_estimable(self):
        res = self.lines(billed=("RR-1=30",))
        self.assertIsNone(res["spend"]["billed_usd"])
        self.assertIsNone(res["spend"]["within_cap"])

    def test_cut_rule(self):
        res = self.lines("--cut", "RR-2")
        self.assertTrue(any("supplement ended" in e for e in res["errors"]))

    def test_order_gap(self):
        res = rr.main(["lines", "--bench", f"RR-2={self.L}/RR-2", "--md", self.out("g.md"), "--json", self.out("g.json")])
        self.assertTrue(any("RR-1" in e for e in res["errors"]))
        self.assertFalse(res["lines"]["RR-1"]["run"])

    def test_cells_csv_skeleton(self):
        self.lines()
        with open(self.out("rr-cells.csv"), encoding="utf-8") as fh:
            rows = fh.read().splitlines()
        self.assertEqual(len(rows), 1 + 60 + 60 + 30 + 30 + 30)
        self.assertTrue(rows[0].startswith("arm,brief,sample,set,primary,cls"))


class Pools(Base):
    def test_pools_as_d1(self):
        out = self.out("pools")
        n_missing = rr.main(["pools", "--line", f"RR-4={self.L}/RR-4", "--out", out])
        self.assertEqual(n_missing, 300 - 28)  # .mgl files: P004 two, P005-P030 one each, P001-P003 none
        with open(os.path.join(out, "P004", "pool.json"), encoding="utf-8") as fh:
            self.assertEqual([c["seed"] for c in json.load(fh)["candidates"]], [21, 22])
        with open(os.path.join(out, "P001", "pool.json"), encoding="utf-8") as fh:
            self.assertEqual(json.load(fh)["candidates"], [])


class Arms(Base):
    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        cls.res = rr.main(["arms", "--cells", os.path.join(cls.root, "arms.csv"),
                           "--md", os.path.join(cls.root, "a.md"), "--json", os.path.join(cls.root, "a.json")])

    def row(self, table, *key):
        names = ("scenario", "arm", "measure") if table == "variance" else ("scenario", "measure", "contrast")
        return next(r for r in self.res[table] if tuple(r[n] for n in names) == key)

    def test_undefined_brief(self):
        self.assertEqual(self.res["undefined_briefs"], fx.PLANTED_ARMS["undefined"])

    def test_planted(self):
        for key, want in fx.PLANTED_ARMS.items():
            if key == "undefined":
                continue
            table = "contrasts" if key[2].startswith("C - ") else "variance"
            got = self.row(table, *key)
            for k, v in want.items():
                self.assertAlmostEqual(got[k], v, places=9, msg=f"{key} {k}")

    def test_scenarios_include_extra_only_when_present(self):
        self.assertIn("RC1 + RC1 extra + RR", {r["scenario"] for r in self.res["variance"]})

    def test_no_p_values(self):
        text = json.dumps(self.res)
        self.assertNotIn("p_value", text)
        self.assertNotIn("holm", text.lower())

    def test_unknown_class_refused(self):
        with self.assertRaises(ValueError):
            rr.cell_values({"cls": "uncertain", "brief": "P001"})

    def test_cell_rules(self):
        self.assertEqual(rr.cell_values({"cls": "failed"})["itt"], 0.0)
        m = rr.cell_values({"cls": "missing_s0"})
        self.assertEqual((m["itt"], m["s0"]), (None, 0.0))
        n = rr.cell_values({"cls": "not_run"})
        self.assertEqual((n["itt"], n["s0"]), (None, None))
        p = rr.cell_values({"cls": "ok", "v1": "1", "v2": "1", "v3": "1", "v4": "1", "v5": ""})
        self.assertAlmostEqual(p["itt"], 0.8)
        self.assertIsNone(p["pp"])


class Helpers(unittest.TestCase):
    def test_hodges_lehmann(self):
        self.assertAlmostEqual(rr.hodges_lehmann([1.0, 2.0, 3.0]), 2.0)
        self.assertIsNone(rr.hodges_lehmann([]))

    def test_d_cell(self):
        self.assertEqual(rr.d_cell(["failed"] * 10, "rank_error:x"), "failed")
        self.assertEqual(rr.d_cell(["not_run"] * 10, "not_ranked"), "not_run")
        self.assertEqual(rr.d_cell(["failed"] * 9 + ["not_run"], "rank_error:x"), "missing_s0")
        self.assertEqual(rr.d_cell(["ok"] + ["failed"] * 9, "ranked"), "ok")
        self.assertEqual(rr.d_cell(["ok"] + ["failed"] * 9, "not_ranked"), "pending_rank")

    def test_aisong_class(self):
        base = {"tokens": 10, "plan_real_path": "ok", "codes": [], "refused_by_cap": 0}
        self.assertEqual(rr.aisong_class(base), "accepted")
        self.assertEqual(rr.aisong_class(base | {"plan_real_path": "failed"}), "failed")
        self.assertEqual(rr.aisong_class(base | {"plan_real_path": "failed", "codes": ["budget.cost"]}), "cap")
        self.assertEqual(rr.aisong_class(base | {"tokens": 0}), "refused")
        self.assertEqual(rr.aisong_class(base | {"tokens": 0, "refused_by_cap": 1}), "cap")

    def test_g2_over_resumed_record(self):
        final = {"tokens": 0, "reached_tokens": 900, "plan_real_path": "failed", "codes": ["provider.http_400"],
                 "refused_by_cap": 0}
        self.assertEqual(rr.aisong_class(final), "failed")  # a segment reached the model: an outcome, not G3
        self.assertEqual(rr.aisong_class(final | {"reached_tokens": 0}), "refused")


if __name__ == "__main__":
    unittest.main(verbosity=1)
