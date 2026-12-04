"""MG-643: the final reconciliation's Round 5 summary (MG-612..MG-643).

The summary lists every Round 5 record and its state, the Round 5 real-validation sub-gate (MG-642), the Round 5 owner
hands-on checks (REAL-SONG-R5 mapped to MG-642; BLIND-LISTENING-R5 and PROMPT-AB-R5 with no ledger sub-gate, never
counted as done) and the release hold. The overall result stays "incomplete" (not "fail") while Round 5 records are
pending and becomes "complete" once they pass. The Round 4 summary keeps its span MG-582..MG-611.

Every case runs on a synthetic temporary git repository with 643 plan entries (Round 3 and Round 4 plans archived,
Round 5 plan active); the live repository is never modified. Earlier scopes stay covered by their own suites."""
import json
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # -I drops the script directory from sys.path
import test_final_reconcile_round3 as r3  # noqa: E402
import test_final_reconcile_round4 as r4  # noqa: E402

REAL_GATES, git, plan_text = r3.REAL_GATES, r3.git, r3.plan_text

FIRST, LAST = 612, 643
OWNER_KEYS = ("REAL-SONG-R5", "BLIND-LISTENING-R5", "PROMPT-AB-R5")


class FinalReconcileRound5SummaryTest(r4.FinalReconcileRound4SummaryTest):
    """Reuses the Round 4 suite's 611-ID layout, then archives the Round 4 plan, activates a Round 5 plan and appends
    the 32 Round 5 records with the `round5` declaration; only the cases defined in this class run (see load_tests)."""

    def setUp(self):
        super().setUp()
        self.layout("round 5 layout", self.build_round5_layout)

    def build_round5_layout(self):
        arch = self.repo / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round4.md"
        (self.repo / "docs/lab/engineering/autocreator.md").replace(arch)
        (self.repo / "docs/lab/engineering/autocreator.md").write_text(plan_text(FIRST, LAST), encoding="utf-8", newline="\n")
        for i in range(FIRST, LAST + 1):
            fid = f"MG-{i:03d}"
            spec = f"specs/{i:03d}-mg-{i:03d}-feature-{i}"
            (self.repo / spec).mkdir(parents=True, exist_ok=True)
            (self.repo / spec / "spec.md").write_text(f"# {fid}\n", encoding="utf-8", newline="\n")
            rv = ({"state": "pending", "scope": REAL_GATES[fid], "evidence": [], "note": f"owner action for {fid}"}
                  if fid in REAL_GATES else {"state": "not_applicable"})
            self.d["features"].append({"id": fid, "name": f"Feature {i}", "state": "pending", "source_revision": None,
                                       "checks": [], "evidence": [], "blocker": None, "spec_path": spec,
                                       "real_validation": rv, "predecessors": [f"MG-{i - 1:03d}"]})
        self.d["round5"] = {"baseline_count": 611, "new_count": 32, "plan": "autocreator.md"}
        idx = self.repo / "docs" / "lab" / "engineering" / "reports" / "feature-evidence.md"
        idx.write_text(idx.read_text(encoding="utf-8") + "".join(f"| MG-{i:03d} | Feature {i} | pending |\n"
                                                                  for i in range(FIRST, LAST + 1)), encoding="utf-8")
        self.save()

    def pass_except(self, *ids):
        self.pass_all()
        for fid in ids:
            self.f(fid).update(state="pending", checks=[], source_revision=None)

    # MG-643 ---------------------------------------------------------------------------------------------------------
    def test_r5_scope_is_643_and_incomplete(self):
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("scope: MG-001..MG-643 (ledger round5: 611 + 32)", out)
        self.assertIn("final reconciliation: incomplete", out)
        self.assertIn("round 5 summary MG-612..MG-643: passed 0 of 32;", out)
        self.assertIn("result incomplete", out)
        rep = self.report()
        self.assertEqual(rep["plan_count"], 643)
        self.assertEqual(rep["round5"]["count"], 32)
        self.assertEqual(rep["round5"]["ids"], "MG-612..MG-643")
        self.assertEqual(rep["round5"]["result"], "incomplete")

    def test_round4_summary_stops_at_611(self):
        rep = self.report()
        self.assertEqual(rep["round4"]["ids"], "MG-582..MG-611")
        self.assertEqual(rep["round4"]["count"], 30)

    def test_live_like_state_lists_open_round5_records(self):
        self.pass_except("MG-633", "MG-642", "MG-643")
        self.f("MG-642")["real_validation"] = {"state": "pending", "scope": REAL_GATES["MG-642"], "evidence": [],
                                               "note": "lead real run under the owner cap"}
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("final reconciliation: incomplete", out)
        self.assertIn("round 5 summary MG-612..MG-643: passed 29 of 32; open MG-633 (pending), MG-642 (pending), "
                      "MG-643 (pending); result incomplete", out)
        r5 = self.report()["round5"]
        self.assertEqual([x["id"] for x in r5["open"]], ["MG-633", "MG-642", "MG-643"])
        self.assertEqual(r5["owner_pending"], 1)
        self.assertEqual([x["id"] for x in r5["real_subgates"]], ["MG-642"])
        self.assertIn("OD-4", r5["release_hold"])

    def test_complete_once_every_round5_record_passes(self):
        self.pass_all()
        r, out = self.verify("--require-complete")
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("final reconciliation: complete", out)
        self.assertIn("round 5 summary MG-612..MG-643: passed 32 of 32; open none; result complete", out)

    def test_owner_checks_fixed_list_and_never_counted_while_pending(self):
        checks = self.report()["round5"]["owner_checks"]
        self.assertEqual([c["key"] for c in checks], list(OWNER_KEYS))
        self.assertTrue(all(c["state"] == "owner-pending" for c in checks))
        by = {c["key"]: c for c in checks}
        self.assertEqual(by["REAL-SONG-R5"]["ids"], ["MG-642"])
        self.assertEqual(by["BLIND-LISTENING-R5"]["ids"], [])
        self.assertEqual(by["PROMPT-AB-R5"]["ids"], [])
        self.pass_all()  # MG-642 sub-gate not_applicable with a note -> REAL-SONG-R5 passes; unmapped checks stay
        by = {c["key"]: c for c in self.report()["round5"]["owner_checks"]}
        self.assertEqual(by["REAL-SONG-R5"]["state"], "pass")
        self.assertEqual(by["BLIND-LISTENING-R5"]["state"], "owner-pending")
        self.assertEqual(by["PROMPT-AB-R5"]["state"], "owner-pending")

    def test_real_run_subgate_pending_keeps_check_pending(self):
        self.pass_all()
        self.f("MG-642")["real_validation"] = {"state": "pending", "scope": REAL_GATES["MG-642"], "evidence": [],
                                               "note": "not run yet"}
        rep = self.report()
        self.assertEqual(rep["result"], "complete")  # sub-gates never decide feature completion
        by = {c["key"]: c for c in rep["round5"]["owner_checks"]}
        self.assertEqual(by["REAL-SONG-R5"]["state"], "owner-pending")
        self.assertEqual(rep["round5"]["owner_pending"], 1)

    def test_owner_check_id_missing_from_ledger_is_r13(self):
        self.d["features"] = [x for x in self.d["features"] if x["id"] != "MG-642"]
        r, out = self.verify()
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("ERROR [R13] MG-642", out)
        self.assertIn("REAL-SONG-R5", out)
        # an R13 of a Round 5 owner check fails the Round 5 result only, never the Round 4 summary (convergence T012)
        rep = self.report()
        self.assertEqual(rep["round5"]["result"], "fail")
        self.assertNotEqual(rep["round4"]["result"], "fail")

    def test_blocked_round5_feature_listed(self):
        self.pass_all()
        self.f("MG-621").update(state="blocked", checks=[], source_revision=None,
                                blocker="Held until the phrase_sentence redesign is merged.")
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("open MG-621 (blocked); result incomplete", out)

    def test_no_round5_summary_without_declaration(self):
        self.d["features"] = [x for x in self.d["features"] if int(x["id"][3:]) < FIRST]
        del self.d["round5"]
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn("round 5 summary", out)
        self.assertNotIn("round5", self.report())

    def test_markdown_section_and_next_actions(self):
        rep = self.report()
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.md").read_text(encoding="utf-8")
        self.assertIn("## Round 5 summary (MG-612..MG-643)", md)
        self.assertIn("## Round 4 summary (MG-582..MG-611)", md)
        sec = md.split("## Round 5 summary", 1)[1]
        for k in OWNER_KEYS:
            self.assertIn(f"| {k} |", sec)
        self.assertIn("OD-4", sec)
        acts = "\n".join(rep["next_actions"])
        self.assertIn("Owner: Round 5 owner check REAL-SONG-R5", acts)
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_ledger_unchanged_by_round5_summary(self):
        self.save()
        before = self.ledger_path.read_bytes()
        self.run_tool("verify")
        self.run_tool("write")
        self.assertEqual(self.ledger_path.read_bytes(), before)


def load_tests(loader, _tests, _pattern):
    # only the MG-643 cases defined here; the inherited Round 3 and Round 4 cases run in their own suites
    cls = FinalReconcileRound5SummaryTest
    return unittest.TestSuite(cls(n) for n in sorted(vars(cls)) if n.startswith("test_"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
