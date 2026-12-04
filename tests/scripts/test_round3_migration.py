"""MG-578 acceptance: the Round 3 migration audit detects missing/duplicate IDs, tampered historical records, status
resets, a re-appended manifest and plan drift, reports allowed progress explicitly, and the activation commit's
ledger.py changes (Round 3 real-validation gates, new non-mock kinds, cumulative owner-review title) stay pinned.
Every defect is planted in an in-memory or temporary copy; the tracked ledger and manifest are never written."""
import copy
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import round3_migration_check as rmc  # noqa: E402
import ledger as ledger_tool  # noqa: E402

TOOL = ROOT / "scripts" / "round3_migration_check.py"
BASELINE, ACTIVATION = "c8955b1", "e637254"
PLAN_FILES = (("round1", "docs/lab/engineering/rounds/archive/autocreator-round1.md"), ("round2", "docs/lab/engineering/rounds/archive/autocreator-round2.md"),
              ("round3", "docs/lab/engineering/rounds/archive/autocreator-round3.md"))  # MG-582: Round 3 plan archived


def git_ledger(rev: str) -> dict:
    r = subprocess.run(["git", "show", f"{rev}:.autonomy/ledger.json"], cwd=ROOT, capture_output=True)
    if r.returncode:
        raise unittest.SkipTest(f"revision {rev} unavailable: {r.stderr.decode(errors='replace')}")
    return json.loads(r.stdout.decode("utf-8"))


def read_json(rel: str) -> dict:
    return json.loads((ROOT / rel).read_text(encoding="utf-8"))


class Fixture:
    cache = None

    @classmethod
    def load(cls):
        if cls.cache is None:
            cls.cache = {
                "ledger": read_json(".autonomy/ledger.json"),
                "manifest": read_json("docs/lab/engineering/rounds/round3/ledger-append.json"),
                "baseline": git_ledger(BASELINE),
                "activation": git_ledger(ACTIVATION),
                "plans": [(n, (ROOT / p).read_text(encoding="utf-8")) for n, p in PLAN_FILES],
                "note": (ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "migration.md").read_text(encoding="utf-8"),
            }
        return copy.deepcopy(cls.cache)


def rec(d: dict, fid: str) -> dict:
    return next(f for f in d["features"] if f["id"] == fid)


class AuditTest(unittest.TestCase):
    def setUp(self):
        self.x = Fixture.load()

    def run_audit(self):
        x = self.x
        return rmc.audit(x["ledger"], x["manifest"], x["baseline"], x["activation"], x["plans"], x["note"])

    def assertFails(self, *needles):
        r = self.run_audit()
        self.assertTrue(r.problems, "expected the audit to fail")
        text = "\n".join(r.problems)
        for n in needles:
            self.assertIn(n, text)
        return r

    def assertPasses(self):
        r = self.run_audit()
        self.assertEqual(r.problems, [], "\n".join(r.problems))
        return r

    def set_plan(self, name, text):
        self.x["plans"] = [(n, text if n == name else t) for n, t in self.x["plans"]]

    def plan(self, name):
        return dict(self.x["plans"])[name]

    # --- US1: contiguous IDs (FR-001, FR-002) ---
    def test_live_repository_passes(self):
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn("ledger 581 MG-001..MG-581 contiguous", info)
        self.assertIn("round1 136, round2 165, round3 280", info)
        # the owner-approved MG-316 wording edit (23e49f4) is reported; any other allowance is a known kind
        self.assertTrue(any("MG-316 documented wording edit" in a for a in r.allowed), r.allowed)
        kinds = ("documented wording edit", "final reconciliation record may progress", "re-gated pass",
                 "lead annotation only", "backed by", "owner-authorized re-freeze")
        for a in r.allowed:
            self.assertTrue(any(k in a for k in kinds), a)

    def test_missing_id(self):
        self.x["ledger"]["features"] = [f for f in self.x["ledger"]["features"] if f["id"] != "MG-400"]
        self.assertFails("MG-400", "missing")

    def test_duplicate_id(self):
        feats = self.x["ledger"]["features"]
        i = next(k for k, f in enumerate(feats) if f["id"] == "MG-400")
        feats.insert(i + 1, copy.deepcopy(feats[i]))
        self.assertFails("MG-400", "duplicate")

    def test_out_of_order(self):
        feats = self.x["ledger"]["features"]
        i = next(k for k, f in enumerate(feats) if f["id"] == "MG-400")
        feats[i], feats[i + 1] = feats[i + 1], feats[i]
        self.assertFails("MG-400", "order")

    def test_plan_entry_in_wrong_document(self):
        r2 = self.plan("round2")
        cut = r2.index("#### MG-301 — ")
        self.set_plan("round2", r2[:cut])
        self.set_plan("round3", r2[cut:] + "\n" + self.plan("round3"))
        self.assertFails("MG-301", "declared in round3")

    def test_plan_entry_without_dependency_line(self):
        lines = self.plan("round3").splitlines()
        h = lines.index(next(l for l in lines if l.startswith("#### MG-450 — ")))
        dep = next(k for k in range(h, h + 6) if lines[k].startswith("**Dependency:**"))
        del lines[dep]
        self.set_plan("round3", "\n".join(lines))
        self.assertFails("MG-450", "dependency")

    # --- US2: historical records preserved, no status reset (FR-003, FR-004) ---
    def test_tampered_historical_record(self):
        rec(self.x["ledger"], "MG-020")["scope"] += " (edited)"
        self.assertFails("MG-020", "scope")

    def test_tampered_progress_field_without_state_change(self):
        rec(self.x["ledger"], "MG-020")["notes"] = ["silently added"]
        self.assertFails("MG-020")

    def test_lead_annotation_only_is_allowed(self):
        f = rec(self.x["ledger"], "MG-020")
        f["divergence"] = "independent of its predecessor (lead note)"
        r = self.assertPasses()
        self.assertTrue(any(a.startswith("MG-020 lead annotation only") for a in r.allowed), r.allowed)

    def test_regate_from_unrelated_revision_fails(self):
        f = rec(self.x["ledger"], "MG-200")
        self.assertEqual(f["state"], "pass")
        f["source_revision"] = "0" * 40
        self.assertFails("MG-200")

    def test_regate_with_failed_check_fails(self):
        f = rec(self.x["ledger"], "MG-200")
        f["checks"] = [dict(f["checks"][0], exit_code=1)] + f["checks"][1:]
        self.assertFails("MG-200")

    def test_owner_refreeze_without_its_evidence_fails(self):
        # the MG-104 re-freeze is accepted only while its real-validation sub-gate cites the named owner evidence
        f = rec(self.x["ledger"], "MG-104")
        f["real_validation"] = dict(f.get("real_validation") or {}, evidence=[])
        self.assertFails("MG-104")

    def test_refreeze_of_unlisted_record_fails(self):
        f = rec(self.x["ledger"], "MG-103")
        f["source_revision"] = "0" * 40
        self.assertFails("MG-103")

    def test_status_reset_pass_to_pending(self):
        f = rec(self.x["ledger"], "MG-100")
        self.assertEqual(f["state"], "pass")
        f["state"] = "pending"
        self.assertFails("MG-100", "reset")

    def test_status_reset_blocked_to_pending(self):
        f = rec(self.x["ledger"], "MG-010")
        self.assertEqual(f["state"], "blocked")
        f.update(state="pending", evidence=f["evidence"] + ["new.json"])
        self.assertFails("MG-010", "reset")

    def test_mg301_progress_is_allowed_and_reported(self):
        rec(self.x["ledger"], "MG-301").update(state="in_progress", notes=["reconciliation started"])
        r = self.assertPasses()
        self.assertTrue(any("MG-301" in a for a in r.allowed), r.allowed)

    def test_mg301_identity_change_fails(self):
        rec(self.x["ledger"], "MG-301")["slug"] = "mg-301-other"
        self.assertFails("MG-301", "slug")

    def test_state_change_with_extended_evidence_is_allowed(self):
        f = rec(self.x["ledger"], "MG-010")
        f.update(state="pass", evidence=f["evidence"] + [".autonomy/evidence/MG-010/new/manifest.json"],
                 blocker=None, source_revision="0" * 40)
        r = self.assertPasses()
        self.assertTrue(any("MG-010" in a for a in r.allowed), r.allowed)

    def test_state_change_without_new_evidence_fails(self):
        rec(self.x["ledger"], "MG-010").update(state="failed")
        self.assertFails("MG-010", "evidence")

    def test_state_change_dropping_baseline_evidence_fails(self):
        f = rec(self.x["ledger"], "MG-135")
        self.assertTrue(f["evidence"])
        f.update(state="pass", evidence=["replacement.json"])
        self.assertFails("MG-135", "evidence")

    # --- US3: append matches manifest and plan (FR-005..FR-007) ---
    def test_reappended_manifest(self):
        self.x["ledger"]["features"] += copy.deepcopy(self.x["manifest"]["features"])
        self.assertFails("MG-302", "duplicate")

    def test_activation_record_differs_from_manifest(self):
        rec(self.x["activation"], "MG-350")["acceptance"] = "changed"
        self.assertFails("MG-350", "manifest")

    def test_activation_record_not_pending(self):
        a = rec(self.x["activation"], "MG-351")
        m = rec(self.x["manifest"], "MG-351")
        a["state"] = m["state"] = "pass"
        self.assertFails("MG-351", "pending")

    def test_documented_wording_edit_requires_migration_note(self):
        self.x["note"] = self.x["note"].replace("MG-316", "MG-3l6")
        self.assertFails("MG-316", "not documented")

    def test_wording_edit_allowance_is_limited_to_text_fields(self):
        for d in (self.x["manifest"], self.x["ledger"]):
            rec(d, "MG-316")["slug"] = "mg-316-renamed"
        self.assertFails("MG-316", "slug")

    def test_undocumented_wording_edit_on_other_record_fails(self):
        for d in (self.x["manifest"], self.x["ledger"]):
            rec(d, "MG-317")["acceptance"] += " (reworded)"
        self.assertFails("MG-317", "activation record differs from manifest")

    def test_ledger_must_follow_current_manifest(self):
        rec(self.x["ledger"], "MG-316")["acceptance"] = rec(self.x["activation"], "MG-316")["acceptance"]
        self.assertFails("MG-316", "acceptance: ledger value differs from manifest")

    def test_manifest_header_tampered(self):
        self.x["manifest"]["new_count"] = 281
        self.assertFails("new_count")

    def test_round3_slug_drift(self):
        rec(self.x["ledger"], "MG-450")["slug"] = "mg-450-renamed"
        self.assertFails("MG-450", "slug")

    def test_round3_predecessor_drift(self):
        rec(self.x["ledger"], "MG-451")["predecessors"] = ["MG-449"]
        self.assertFails("MG-451", "predecessors")

    def test_plan_scope_drift(self):
        text = self.plan("round3")
        f = rec(self.x["ledger"], "MG-460")
        self.assertIn(f["scope"], text)
        self.set_plan("round3", text.replace(f"**Scope:** {f['scope']}", "**Scope:** Something else.", 1))
        self.assertFails("MG-460", "scope")

    def test_round4_records_accepted_only_with_round4_block(self):
        extra = copy.deepcopy(self.x["ledger"]["features"][-1])
        extra.update(id="MG-582", name="Round 4 tooling bootstrap", predecessors=["MG-581"])
        self.x["ledger"]["features"] = [f for f in self.x["ledger"]["features"] if int(f["id"][3:]) <= 581] + [extra]
        self.x["ledger"].pop("round4", None)
        self.x["ledger"].pop("round5", None)
        self.x["ledger"].pop("round6", None)
        self.x["ledger"].pop("round6_amendments", None)  # Round 6 amendment rp178
        self.assertFails("MG-582", "unexpected")
        self.x["ledger"]["round4"] = {"baseline_count": 581, "new_count": 1}
        r = self.assertPasses()
        self.assertTrue(any("later rounds: 1 records" in i for i in r.info), r.info)

    def test_round3_progress_passes(self):
        rec(self.x["ledger"], "MG-302").update(state="in_progress", started_utc="2026-11-30T00:00:00+00:00",
                                               notes=["bound"], next_action="implement")
        self.assertPasses()


class Round3LedgerChangesTest(unittest.TestCase):
    """Pins the activation commit's scripts/ledger.py changes (FR-011)."""

    NEW_KINDS = ("real-desktop", "real-performance", "real-recovery", "real-midi-device")

    def setUp(self):
        self.d = read_json(".autonomy/ledger.json")

    def test_round3_real_gates_match_ledger_records(self):
        r3 = {k: v for k, v in ledger_tool.REAL_GATES.items() if 302 <= int(k[3:]) <= 581}
        self.assertEqual(len(r3), 16)
        with_gate = {f["id"] for f in self.d["features"][301:581] if f["real_validation"]["state"] != "not_applicable"}
        self.assertEqual(set(r3), with_gate)
        for fid, scope in r3.items():
            self.assertEqual(rec(self.d, fid)["real_validation"]["scope"], scope, fid)

    def test_new_non_mock_kinds_present(self):
        for k in self.NEW_KINDS:
            self.assertIn(k, ledger_tool.NON_MOCK_KINDS)
        self.assertNotIn("mock", ledger_tool.NON_MOCK_KINDS)

    def test_new_kinds_satisfy_real_validation_pass_and_mock_does_not(self):
        for f in self.d["features"]:  # pristine all-pending ledger, as in test_ledger.py
            f.update(state="pending", checks=[], evidence=[], source_revision=None, divergence=None, blocker=None)
        for fid, kind in zip(("MG-302", "MG-314", "MG-351", "MG-521"), self.NEW_KINDS):
            rec(self.d, fid)["real_validation"].update(state="pass", evidence=[{"kind": kind}])
        rec(self.d, "MG-523")["real_validation"].update(state="pass", evidence=[{"kind": "mock"}])
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            p.write_text(json.dumps(self.d), encoding="utf-8")
            env = dict(os.environ, MG_LEDGER_PATH=str(p))
            r = subprocess.run([sys.executable, "-I", str(ROOT / "scripts" / "ledger.py"), "validate"], cwd=ROOT,
                               env=env, capture_output=True, text=True)
        errs = [l for l in r.stdout.splitlines() if "real_validation pass requires" in l]
        self.assertEqual([e.split(":")[0].split()[-1] for e in errs], ["MG-523"], r.stdout)

    def test_owner_review_title_is_cumulative(self):
        # MG-582: the title names Round 4 once the ledger declares it
        # MG-612: and Round 5 once the ledger declares that
        title = f"# Cumulative owner review (Rounds 1–{max(3, ledger_tool.newest_round(self.d) or 3)})"
        self.assertEqual(ledger_tool.render_owner_review(self.d).splitlines()[0], title)
        committed = (ROOT / "docs" / "lab" / "engineering" / "rounds" / "round2" / "owner-review.md").read_text(encoding="utf-8").splitlines()[0]
        self.assertEqual(committed, title)


class CliTest(unittest.TestCase):
    def setUp(self):
        self.x = Fixture.load()
        self.tmp = Path(tempfile.mkdtemp())

    def tearDown(self):
        import shutil
        shutil.rmtree(self.tmp, ignore_errors=True)

    def files(self):
        out = {}
        for key in ("ledger", "manifest", "baseline", "activation"):
            p = self.tmp / f"{key}.json"
            p.write_text(json.dumps(self.x[key]), encoding="utf-8")
            out[key] = str(p)
        return out

    def cli(self, *extra, files=None):
        f = files or self.files()
        args = [sys.executable, "-I", str(TOOL), "check", "--ledger", f["ledger"], "--manifest", f["manifest"],
                "--baseline-ledger", f["baseline"], "--activation-ledger", f["activation"], "--no-validators", *extra]
        return subprocess.run(args, cwd=ROOT, capture_output=True, text=True)

    def test_cli_ok(self):
        r = self.cli()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("round3 migration: OK", r.stdout)
        self.assertIn("validators: skipped", r.stdout)

    def test_cli_tampered_exits_1(self):
        rec(self.x["ledger"], "MG-020")["name"] = "Renamed"
        r = self.cli()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("FAIL: MG-020", r.stdout)
        self.assertRegex(r.stdout, r"round3 migration: FAILED \(\d+ problems?\)")

    def test_cli_unreadable_input_exits_2(self):
        f = self.files()
        f["ledger"] = str(self.tmp / "missing.json")
        r = self.cli(files=f)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("FAIL:", r.stdout)

    def test_cli_unknown_revision_exits_2(self):
        r = subprocess.run([sys.executable, "-I", str(TOOL), "check", "--baseline-rev", "0" * 40, "--no-validators"],
                           cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("0" * 40, r.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=2)
