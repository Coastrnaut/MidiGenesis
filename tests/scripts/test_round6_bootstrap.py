"""Round 6 bootstrap preparation: scripts/round6_bootstrap.py maps the research proposal's R6 ids to MG-644.. in the
proposal's mg_order, refuses R6-number order (predecessors not earlier), renders plan entries that ledger.py parses
back to the same records, and a dry run on a temporary ledger and plan copy validates with 0 errors.

Synthetic proposals only (the research proposal changes on its own branch); the repository ledger and the active plan
are never written."""
import copy
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import round6_bootstrap as B  # noqa: E402

TOOL = ROOT / "scripts" / "round6_bootstrap.py"


def feature(n: int, preds: list, phase: str = "Round 6 test phase") -> dict:
    fid = f"R6-{n:03d}"
    return {"id": fid, "name": f"Synthetic feature {n}", "phase": phase, "predecessors": preds,
            "slug": f"r6-{n:03d}-synthetic-feature-{n}", "spec_path": f"specs/r6-{n:03d}-synthetic-feature-{n}",
            "scope": f"Do synthetic thing {n} (a, b; c)", "acceptance": f"Thing {n} is checked by a test",
            "state": "pending", "attempts": 0, "source_revision": None, "started_utc": None, "updated_utc": None,
            "checks": [], "evidence": [], "blocker": None, "divergence": None, "notes": [],
            "real_validation": {"state": "not_applicable"},
            "next_action": "bind feature and execute actual SpecKit workflow",
            "speckit_prompts": f"docs/lab/round6/prompts.md#r6-{n:03d}", "paper_claims": [], "theme": "T1",
            "experiments": [], "evidence_expected": [], "files": [], "kind": "build", "cost": "S"}


def proposal() -> dict:
    """R6-001 bootstrap; R6-003 feeds R6-002 (a later R6 number in an earlier batch), as in the real proposal."""
    feats = [feature(1, ["MG-643"], "Round 6 bootstrap"), feature(2, ["R6-001", "R6-003"]), feature(3, ["R6-001"])]
    return {"format": B.PROPOSAL_FORMAT, "historical_count": 643, "new_count": 3, "cumulative_count": 646,
            "batches": [{"index": 1, "features": ["R6-001"]}, {"index": 2, "features": ["R6-003"]},
                        {"index": 3, "features": ["R6-002"]}],
            "mg_order": ["R6-001", "R6-003", "R6-002"], "features": feats}


class MappingTest(unittest.TestCase):
    def test_mg_order_mapping(self):
        m, es, errs = B.prepare(proposal())
        self.assertEqual(errs, [])
        self.assertEqual(m, {"R6-001": "MG-644", "R6-003": "MG-645", "R6-002": "MG-646"})
        self.assertEqual(es[2]["predecessors"], ["MG-644", "MG-645"])
        self.assertEqual(es[1]["slug"], "mg-645-synthetic-feature-3")

    def test_r6_number_order_refused(self):
        _m, _es, errs = B.prepare(proposal(), "r6")
        self.assertTrue(any("R6-002 (MG-645): predecessor R6-003 (MG-646) not earlier" in e for e in errs), errs)

    def test_r6_number_order_cli_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger-proposal.json"
            p.write_text(json.dumps(proposal()), encoding="utf-8")
            r = subprocess.run([sys.executable, "-I", str(TOOL), "map", "--proposal", str(p), "--order", "r6"],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 1, r.stdout)
            self.assertIn("map refused (1 problem(s))", r.stdout)
            r = subprocess.run([sys.executable, "-I", str(TOOL), "map", "--proposal", str(p)],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout)
            self.assertIn("R6-003\tMG-645\tbatch 2", r.stdout)

    def test_bad_mg_order_refused(self):
        for mut in (lambda d: d["mg_order"].pop(), lambda d: d["mg_order"].append("R6-001"),
                    lambda d: d["mg_order"].__setitem__(0, "R6-099")):
            d = proposal()
            mut(d)
            _m, _es, errs = B.prepare(d)
            self.assertTrue(any("mg_order must list every feature id exactly once" in e for e in errs), errs)

    def test_counts_and_unknown_predecessor_refused(self):
        d = proposal()
        d["new_count"] = 4
        self.assertTrue(any("new_count" in e for e in B.prepare(d)[2]))
        d = proposal()
        d["features"][2]["predecessors"] = ["R6-777"]
        self.assertTrue(any("predecessor R6-777 unknown" in e for e in B.prepare(d)[2]))
        d = proposal()
        d["features"][2]["predecessors"] = ["MG-700"]  # not a prior record
        self.assertTrue(any("predecessor MG-700 unknown" in e for e in B.prepare(d)[2]))

    def test_plan_grammar_problems_refused(self):
        d = proposal()
        d["features"][1]["scope"] = "two\nlines"
        d["features"][2]["scope"] = "has **Acceptance:** inside"
        errs = B.prepare(d)[2]
        self.assertTrue(any("line break" in e for e in errs) and any("field marker" in e for e in errs), errs)


class RoundTripTest(unittest.TestCase):
    def test_section_parses_back(self):
        m, es, errs = B.prepare(proposal())
        self.assertEqual(errs, [])
        with tempfile.TemporaryDirectory() as tmp:
            plan = Path(tmp) / "plan.md"
            plan.write_text(B.render_section(es), encoding="utf-8")
            L = B._ledger_module()
            old = L.plan_docs
            try:
                L.plan_docs = lambda: [plan]
                parsed = L.parse_spec()
            finally:
                L.plan_docs = old
        self.assertEqual([p["id"] for p in parsed], ["MG-644", "MG-645", "MG-646"])
        records = [L.build_record(p) for p in parsed]
        self.assertEqual(B.record_diffs(proposal(), m, records), [])
        self.assertEqual(records[0]["spec_path"], "specs/644-mg-644-synthetic-feature-1")


    def test_plan_section_binds_with_speckit_feature(self):
        import speckit_feature  # noqa: E402
        with tempfile.TemporaryDirectory() as tmp:
            prop = Path(tmp) / "ledger-proposal.json"
            prop.write_text(json.dumps(proposal()), encoding="utf-8")
            out = Path(tmp) / "docs" / "lab" / "engineering" / "rounds" / "round6" / "round6-plan.md"
            r = subprocess.run([sys.executable, "-I", str(TOOL), "plan-section", "--proposal", str(prop),
                                "--out", str(out)], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            e = speckit_feature.plan_entry("MG-646", Path(tmp))
        self.assertEqual(e, {"id": "MG-646", "name": "Synthetic feature 2", "slug": "mg-646-synthetic-feature-2",
                             "spec_path": "specs/646-mg-646-synthetic-feature-2"})


class DryRunTest(unittest.TestCase):
    def test_dry_run_validates_and_leaves_repository_alone(self):
        repo_ledger = ROOT / ".autonomy" / "ledger.json"
        before = repo_ledger.read_bytes()
        d = json.loads(before)
        if "round6" in d or len(d["features"]) != 643:
            self.skipTest("repository ledger is already past Round 5")
        with tempfile.TemporaryDirectory() as tmp:
            rc, rep = B.dry_run(proposal(), repo_ledger, Path(tmp))
            self.assertEqual(rc, 0, rep)
            self.assertEqual(rep["validate_rc"], 0)
            self.assertIn("ledger valid", rep["validate_out"])
            self.assertEqual(rep["span"], "MG-644..MG-646")
            out = json.loads((Path(tmp) / "ledger-round6-dryrun.json").read_text(encoding="utf-8"))
            self.assertEqual(out["round6"]["new_count"], 3)
            self.assertEqual(out["features"][:643], d["features"])
            imap = json.loads((Path(tmp) / "id-map-dryrun.json").read_text(encoding="utf-8"))
            self.assertEqual([(f["r6"], f["mg"], f["batch"]) for f in imap["features"]],
                             [("R6-001", "MG-644", 1), ("R6-003", "MG-645", 2), ("R6-002", "MG-646", 3)])
        self.assertEqual(repo_ledger.read_bytes(), before)

    def test_dry_run_refuses_r6_order_proposal(self):
        d = proposal()
        d["mg_order"] = ["R6-001", "R6-002", "R6-003"]
        with tempfile.TemporaryDirectory() as tmp:
            rc, rep = B.dry_run(d, ROOT / ".autonomy" / "ledger.json", Path(tmp))
            self.assertEqual(rc, 1)
            self.assertTrue(any("not earlier" in e for e in rep["errors"]), rep)
            self.assertFalse((Path(tmp) / "ledger-round6-dryrun.json").exists())


if __name__ == "__main__":
    unittest.main()
