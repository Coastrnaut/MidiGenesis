"""MG-610: the final reconciliation's Round 4 summary (MG-582..MG-610 plus the owner amendment MG-611).

The summary lists every Round 4 record and its state, the Round 4 real-validation sub-gates, the ten owner hands-on
checks mapped to their ledger sub-gates (never counted as done while one is pending) and the release hold. The overall
result stays "incomplete" (not "fail") while MG-607, MG-609 or MG-610 are pending and becomes "complete" once they pass.

Every case runs on a synthetic temporary git repository with 611 plan entries (Round 3 plan archived, Round 4 plan
active); the live repository is never modified. The MG-301 and MG-580 scopes stay covered by their own suites."""
import json
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # -I drops the script directory from sys.path
import test_final_reconcile_round3 as r3  # noqa: E402

REAL_GATES, git, plan_text = r3.REAL_GATES, r3.git, r3.plan_text

ROUND4_PLAN_LAST = 610
AMENDMENT = 611
OWNER_KEYS = ("NR-R4", "HC-R4", "AX-R4", "SCREENSHOT-REVIEW", "LISTENING", "MIDI-DEVICE", "GPU-CONSOLE", "CLEAN-VM",
              "POWER-CUT", "ABLETON-IMPORT")


def amendment_text(i):
    return (f"\n| MG-{i:03d} | Phase | Feature {i} | pending |\n\n#### MG-{i:03d} — Feature {i}\n\n"
            f"**Dependency:** MG-594. **Spec slug:** mg-{i:03d}-feature-{i}. **Scope:** Scope {i}. "
            f"**Acceptance:** Acceptance {i}.\n")


class FinalReconcileRound4SummaryTest(r3.FinalReconcileRound3Test):
    """Reuses the Round 3 suite's fixture and helpers on a 611-ID ledger with the Round 4 declaration; only the cases
    defined in this class run (see load_tests)."""

    def setUp(self):
        super().setUp()
        self.layout("round 4 layout", self.build_round4_layout)

    def build_round4_layout(self):
        arch = self.repo / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round3.md"
        (self.repo / "docs/lab/engineering/autocreator.md").replace(arch)
        (self.repo / "docs/lab/engineering/autocreator.md").write_text(plan_text(582, ROUND4_PLAN_LAST) + amendment_text(AMENDMENT),
                                                  encoding="utf-8", newline="\n")
        self.extend(with_amendment=True)
        self.save()

    def edit(self, rel, old, new):
        super().edit("docs/lab/engineering/rounds/archive/autocreator-round3.md" if rel == "docs/lab/engineering/autocreator.md" else rel, old, new)

    def extend(self, with_amendment):
        last = AMENDMENT if with_amendment else ROUND4_PLAN_LAST
        for i in range(582, last + 1):
            fid = f"MG-{i:03d}"
            spec = f"specs/{i:03d}-mg-{i:03d}-feature-{i}"
            (self.repo / spec).mkdir(parents=True, exist_ok=True)
            (self.repo / spec / "spec.md").write_text(f"# {fid}\n", encoding="utf-8", newline="\n")
            rv = ({"state": "pending", "scope": REAL_GATES[fid], "evidence": [], "note": f"owner action for {fid}"}
                  if fid in REAL_GATES else {"state": "not_applicable"})
            self.d["features"].append({"id": fid, "name": f"Feature {i}", "state": "pending", "source_revision": None,
                                       "checks": [], "evidence": [], "blocker": None, "spec_path": spec,
                                       "real_validation": rv, "predecessors": [f"MG-{i - 1:03d}"]})
        self.d["round4"] = {"baseline_count": 581, "new_count": 29, "plan": "autocreator.md"}
        idx = self.repo / "docs" / "lab" / "engineering" / "reports" / "feature-evidence.md"
        idx.write_text(idx.read_text(encoding="utf-8") + "".join(f"| MG-{i:03d} | Feature {i} | pending |\n"
                                                                  for i in range(582, last + 1)), encoding="utf-8")

    def pass_round4_except(self, *ids):
        model = self.f("MG-005")
        for i in range(582, AMENDMENT + 1):
            x = self.f(f"MG-{i:03d}")
            if x["id"] in ids:
                continue
            x.update(state="pass", source_revision=model["source_revision"], checks=[dict(model["checks"][0])])

    # MG-610 ---------------------------------------------------------------------------------------------------------
    def test_r4_scope_is_611_every_id_present(self):
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("scope: MG-001..MG-611 (ledger round4: 581 + 29 + 1 owner amendment(s) (MG-611))", out)
        self.assertIn("final reconciliation: incomplete", out)
        rep = self.report()
        self.assertEqual(rep["plan_count"], 611)
        self.assertEqual(rep["ledger_count"], 611)
        self.assertEqual(rep["round4"]["count"], 30)

    def test_live_like_state_is_incomplete_not_fail(self):
        self.pass_all()
        for fid in ("MG-607", "MG-609", "MG-610"):
            self.f(fid).update(state="pending", checks=[], source_revision=None)
        for fid in ("MG-607", "MG-608", "MG-609"):
            self.f(fid)["real_validation"] = {"state": "pending", "scope": REAL_GATES[fid], "evidence": [],
                                              "note": f"owner action for {fid}"}
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("final reconciliation: incomplete", out)
        self.assertIn("round 4 summary MG-582..MG-611: passed 27 of 30; open MG-607 (pending), MG-609 (pending), "
                      "MG-610 (pending); result incomplete", out)
        rep = self.report()
        r4 = rep["round4"]
        self.assertEqual(r4["ids"], "MG-582..MG-611")
        self.assertEqual(r4["count"], 30)
        self.assertEqual(r4["passed"], 27)
        self.assertEqual([x["id"] for x in r4["open"]], ["MG-607", "MG-609", "MG-610"])
        self.assertEqual(r4["result"], "incomplete")
        self.assertEqual(r4["owner_pending"], 3)
        self.assertEqual({x["id"] for x in r4["real_subgates"]}, {"MG-607", "MG-608", "MG-609"})
        self.assertIn("OD-4", r4["release_hold"])
        r, out = self.verify("--require-complete")
        self.assertEqual(r.returncode, 1, out)

    def test_complete_once_607_609_610_pass(self):
        self.pass_all()
        r, out = self.verify("--require-complete")
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("final reconciliation: complete", out)
        self.assertIn("passed 30 of 30; open none; result complete", out)

    def test_owner_pending_subgates_never_counted_as_passed(self):
        self.pass_all()
        self.f("MG-608")["real_validation"] = {"state": "pending", "scope": REAL_GATES["MG-608"], "evidence": [],
                                               "note": "Narrator pending"}
        rep = self.report()
        r4 = rep["round4"]
        self.assertEqual(rep["result"], "complete")  # sub-gates never decide feature completion (clarification 1)
        self.assertEqual(r4["owner_pending"], 1)
        row = next(x for x in r4["real_subgates"] if x["id"] == "MG-608")
        self.assertEqual(row["state"], "pending")
        checks = {c["key"]: c for c in r4["owner_checks"]}
        for k in ("NR-R4", "HC-R4", "AX-R4"):
            self.assertEqual(checks[k]["state"], "owner-pending", k)
            self.assertEqual(checks[k]["ids"], ["MG-608"])

    def test_owner_checks_fixed_list_and_states(self):
        rep = self.report()
        checks = rep["round4"]["owner_checks"]
        self.assertEqual([c["key"] for c in checks], list(OWNER_KEYS))
        self.assertTrue(all(c["state"] == "owner-pending" for c in checks))
        self.pass_all()  # every sub-gate not_applicable with a note -> mapped checks pass, Ableton stays pending
        checks = {c["key"]: c for c in self.report()["round4"]["owner_checks"]}
        self.assertEqual(checks["NR-R4"]["state"], "pass")
        self.assertEqual(checks["CLEAN-VM"]["state"], "pass")
        self.assertEqual(checks["ABLETON-IMPORT"]["ids"], [])
        self.assertEqual(checks["ABLETON-IMPORT"]["state"], "owner-pending")

    def test_not_applicable_without_note_is_not_pass(self):
        self.pass_all()
        self.f("MG-429")["real_validation"] = {"state": "not_applicable", "scope": REAL_GATES["MG-429"],
                                               "evidence": []}
        checks = {c["key"]: c for c in self.report()["round4"]["owner_checks"]}
        self.assertEqual(checks["GPU-CONSOLE"]["state"], "owner-pending")

    def test_owner_check_id_missing_from_ledger_is_r13(self):
        self.d["features"] = [x for x in self.d["features"] if x["id"] != "MG-429"]
        r, out = self.verify()
        self.assertEqual(r.returncode, 1, out)
        self.assertIn("ERROR [R13] MG-429", out)
        self.assertIn("GPU-CONSOLE", out)

    def test_blocked_round4_feature_listed(self):
        self.pass_all()
        self.f("MG-600").update(state="blocked", checks=[], source_revision=None, blocker="Owner decision pending.")
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("final reconciliation: incomplete", out)
        self.assertIn("open MG-600 (blocked); result incomplete", out)

    def test_without_amendment_span_ends_at_610(self):
        self.d["features"] = [x for x in self.d["features"] if x["id"] != "MG-611"]
        act = self.repo / "docs/lab/engineering/autocreator.md"
        act.write_text(plan_text(582, ROUND4_PLAN_LAST), encoding="utf-8", newline="\n")
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn("round 4 summary MG-582..MG-610: passed 0 of 29", out)

    def test_no_round4_summary_without_declaration(self):
        self.d["features"] = [x for x in self.d["features"] if int(x["id"][3:]) < 582]
        del self.d["round4"]
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn("round 4 summary", out)
        self.assertNotIn("round4", self.report())

    def test_markdown_section_and_next_actions(self):
        rep = self.report()
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "final-reconciliation.md").read_text(encoding="utf-8")
        self.assertIn("## Round 4 summary (MG-582..MG-611)", md)
        self.assertIn("| NR-R4 |", md)
        self.assertIn("| ABLETON-IMPORT |", md)
        self.assertIn("OD-4", md.split("## Round 4 summary", 1)[1])
        acts = "\n".join(rep["next_actions"])
        self.assertIn("Owner: Round 4 owner check NR-R4", acts)
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_ledger_unchanged_by_round4_summary(self):
        self.save()
        before = self.ledger_path.read_bytes()
        self.run_tool("verify")
        self.run_tool("write")
        self.assertEqual(self.ledger_path.read_bytes(), before)
        self.assertEqual(json.loads(before)["round4"]["new_count"], 29)


def load_tests(loader, _tests, _pattern):
    # only the MG-610 cases defined here; the inherited Round 3 cases run in their own suite
    cls = FinalReconcileRound4SummaryTest
    return unittest.TestSuite(cls(n) for n in sorted(vars(cls)) if n.startswith("test_"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
