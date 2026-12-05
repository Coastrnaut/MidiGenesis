"""MG-612 acceptance: `ledger.py extend --round 5` appends the 32 Round 5 records from the active plan after the 611
existing ones (MG-001..MG-611, Round 4 owner amendment included) without altering any of them, refuses every unsafe
input without writing, and every ledger-dependent checker passes both on the 611-record ledger (Round 5 planned) and on
a 643-record ledger produced by the extend on a temporary copy.

The repository ledger is never written: every extend runs on a temporary copy (MG_LEDGER_PATH) or in memory. If the
repository ledger is already extended, the tests derive the pre-extend copy by removing the Round 5 records and block."""
import copy
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import ledger as L  # noqa: E402
import feature_evidence  # noqa: E402
import final_reconcile  # noqa: E402


def handoff_check(root, ledger):
    """MG-851: the Round 3/4 handoff check is `mg_repo_check handoff` (binary path in MG_REPO_CHECK_EXE, set by
    CTest); returns (errors, info) as scripts/handoff_check.py check(root, ledger=...) did."""
    exe = os.environ.get("MG_REPO_CHECK_EXE")
    if not exe:
        raise unittest.SkipTest("MG_REPO_CHECK_EXE is not set (run through CTest)")
    r = subprocess.run([exe, "handoff", "--root", str(root), "--ledger", str(ledger)], capture_output=True, text=True,
                       encoding="utf-8", errors="replace", timeout=300)
    lines = r.stdout.splitlines()
    if r.returncode not in (0, 1):
        raise AssertionError(f"mg_repo_check handoff exit {r.returncode}: {r.stdout}{r.stderr}")
    return [l for l in lines if l.startswith("ERROR ")], [l for l in lines if l.startswith("info: ")]
import speckit_feature  # noqa: E402

TOOL = ROOT / "scripts" / "ledger.py"
R5_IDS = [f"MG-{i:03d}" for i in range(612, 644)]
REAL5 = {"MG-642"}
CFG = L.ROUNDS[5] if hasattr(L, "ROUNDS") else None


def canon(obj) -> str:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def pre_extend_ledger() -> dict:
    d = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    d["features"] = [f for f in d["features"] if int(f["id"][3:]) <= 611]
    d.pop("round5", None)
    d.pop("round6", None)  # MG-644: the live ledger may already declare Round 6 (MG-644..MG-827)
    d.pop("round6_amendments", None)  # Round 6 amendment rp178
    if int(str(d.get("current", "MG-001"))[3:]) > 611:
        d["current"] = "MG-582"
    return d


def manifest() -> dict:
    return json.loads((ROOT / "docs" / "lab" / "engineering" / "rounds" / "round5" / "ledger-append.json").read_text(encoding="utf-8"))


def head() -> str:
    return subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()


def assert_head_or_ancestor(tc, rev: str) -> None:
    tc.assertRegex(rev, r"^[0-9a-f]{40}$")
    r = subprocess.run(["git", "-C", str(ROOT), "merge-base", "--is-ancestor", rev, "HEAD"], capture_output=True)
    tc.assertEqual(r.returncode, 0, f"{rev} is not HEAD or an ancestor of HEAD")


def run(ledger: Path, *args: str) -> subprocess.CompletedProcess:
    env = dict(os.environ, MG_LEDGER_PATH=str(ledger))
    return subprocess.run([sys.executable, "-I", str(TOOL), *args], cwd=ROOT, env=env, capture_output=True,
                          text=True, encoding="utf-8", errors="replace")


def extend5(d, plan=None, man=None, rev=None):
    return L.plan_extend(d, L.parse_spec() if plan is None else plan, manifest() if man is None else man,
                         rev or head(), L.ROUNDS[5])


class Fixture:
    cache = None

    @classmethod
    def get(cls):
        if cls.cache is None:
            pre = pre_extend_ledger()
            post, errs = extend5(pre)
            if errs:
                raise AssertionError("simulated extend refused: " + "; ".join(errs))
            cls.cache = (pre, post)
        return copy.deepcopy(cls.cache[0]), copy.deepcopy(cls.cache[1])


class ExtendCliTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.ledger = self.tmp / "ledger.json"
        self.pre = pre_extend_ledger()
        self.ledger.write_text(json.dumps(self.pre, indent=2) + "\n", encoding="utf-8")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def extend(self, *extra):
        return run(self.ledger, "extend", "--round", "5", "--baseline-rev", "HEAD", *extra)

    def test_extend_appends_32_pending_and_keeps_prior_records(self):
        before = [canon(f) for f in self.pre["features"]]
        r = self.extend()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("32 records appended (MG-612..MG-643); 611 prior records unchanged", r.stdout)
        d = json.loads(self.ledger.read_text(encoding="utf-8"))
        self.assertEqual(len(d["features"]), 643)
        self.assertEqual([canon(f) for f in d["features"][:611]], before)
        new = d["features"][611:]
        self.assertEqual([f["id"] for f in new], R5_IDS)
        model = next(f for f in self.pre["features"] if f["id"] == "MG-610")
        for f in new:
            self.assertEqual(f["state"], "pending", f["id"])
            self.assertEqual((f["checks"], f["evidence"], f["notes"], f["attempts"]), ([], [], [], 0), f["id"])
            self.assertIsNone(f["source_revision"])
            self.assertEqual(f["spec_path"], f"specs/{f['id'][3:]}-{f['slug']}")
            self.assertEqual(f["next_action"], "bind feature and execute actual SpecKit workflow")
            self.assertEqual(list(f), list(model), "same field set and order as the Round 4 records")
            self.assertFalse(f["scope"].endswith(".") or f["acceptance"].endswith("."), f["id"])
            want = "pending" if f["id"] in REAL5 else "not_applicable"
            self.assertEqual(f["real_validation"]["state"], want, f["id"])
        self.assertEqual(new[0]["predecessors"], ["MG-611"])
        for a, b in zip(new, new[1:]):
            self.assertEqual(b["predecessors"], [a["id"]])
        self.assertEqual(new[0]["spec_path"], "specs/612-mg-612-round-5-tooling-bootstrap")
        r5 = d["round5"]
        self.assertEqual((r5["baseline_count"], r5["new_count"]), (611, 32))
        # HEAD may move while the suite runs (other sessions commit to the shared checkout): the baseline must be
        # the HEAD captured at extend time, i.e. a full commit id that is HEAD or one of its ancestors.
        assert_head_or_ancestor(self, r5["baseline_revision"])
        self.assertEqual(r5["plan"], "autocreator.md")
        self.assertEqual(r5["historical_plan"], "docs/lab/engineering/rounds/archive/autocreator-round4.md")
        self.assertEqual(r5["append_manifest"], "docs/lab/engineering/rounds/round5/ledger-append.json")
        self.assertEqual(r5["owner_plan"], "docs/lab/engineering/rounds/round5/round5-plan.md")
        digest = hashlib.sha256(canon(self.pre["features"]).encode("utf-8")).hexdigest()
        self.assertEqual(r5["baseline_records_sha256"], digest)
        for k in ("round2", "round3", "round4", "current", "schema", "spec", "created_utc"):
            self.assertEqual(canon(d[k]), canon(self.pre[k]), k)
        self.assertEqual(run(self.ledger, "validate").returncode, 0)

    def test_extend_twice_is_refused_and_writes_nothing(self):
        self.assertEqual(self.extend().returncode, 0)
        data = self.ledger.read_bytes()
        r = self.extend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("round5 already declared", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_dry_run_writes_nothing(self):
        data = self.ledger.read_bytes()
        r = self.extend("--dry-run")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("dry run: would append 32 records (MG-612..MG-643); nothing written", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_refusal_writes_nothing(self):
        self.pre["features"].pop(600)
        self.ledger.write_text(json.dumps(self.pre), encoding="utf-8")
        data = self.ledger.read_bytes()
        r = self.extend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("REFUSED", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)
        self.assertFalse(self.ledger.with_suffix(".json.tmp").exists())

    def test_round4_extend_on_extended_ledger_refused(self):
        r = run(self.ledger, "extend", "--round", "4", "--baseline-rev", "HEAD", "--dry-run")
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("round4 already declared", r.stdout)

    def test_unsupported_round(self):
        r = run(self.ledger, "extend", "--round", "7")  # MG-644: Round 6 is supported
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_manifest_check_and_write(self):
        r = run(self.ledger, "extend", "--round", "5", "--check-manifest")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("manifest up to date (32 records)", r.stdout)
        r = run(self.ledger, "extend", "--round", "4", "--check-manifest")
        self.assertEqual(r.returncode, 0, "Round 4 manifest still current: " + r.stdout + r.stderr)
        m = manifest()
        m["features"][5]["scope"] = "drifted"
        p = self.tmp / "m.json"
        p.write_text(json.dumps(m), encoding="utf-8")
        r = run(self.ledger, "extend", "--round", "5", "--check-manifest", "--manifest", str(p))
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("STALE", r.stdout)
        r = run(self.ledger, "extend", "--round", "5", "--write-manifest", "--manifest", str(p))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(canon(json.loads(p.read_text(encoding="utf-8"))), canon(manifest()))

    def test_amend_round4_refused_after_round5(self):
        self.assertEqual(self.extend().returncode, 0)
        data = self.ledger.read_bytes()
        r = run(self.ledger, "amend-round4", "MG-611", "--dry-run")
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("round5", r.stdout + r.stderr)
        self.assertEqual(self.ledger.read_bytes(), data)


class ExtendRefusalTest(unittest.TestCase):
    """Pure extend core: every refusal names the problem and never mutates its input."""

    def setUp(self):
        self.pre = pre_extend_ledger()
        self.plan = L.parse_spec()
        self.manifest = manifest()

    def refused(self, *needles, d=None, plan=None, man=None):
        d = self.pre if d is None else d
        before = canon(d)
        out, errs = extend5(d, self.plan if plan is None else plan, self.manifest if man is None else man)
        self.assertIsNone(out)
        self.assertTrue(errs, "expected a refusal")
        text = "\n".join(errs)
        for n in needles:
            self.assertIn(n, text)
        self.assertEqual(canon(d), before, "input ledger must not change")

    def entry(self, plan, fid):
        return next(e for e in plan if e["id"] == fid)

    def test_simulated_extend_ok(self):
        out, errs = extend5(self.pre)
        self.assertEqual(errs, [])
        self.assertEqual(len(out["features"]), 643)
        self.assertEqual(L.declared_total(out), 643)

    def test_round5_block_present(self):
        d = copy.deepcopy(self.pre)
        d["round5"] = {"baseline_count": 611, "new_count": 32}
        self.refused("round5 already declared", d=d)

    def test_round5_record_already_in_ledger(self):
        d = copy.deepcopy(self.pre)
        d["features"].append(L.build_record(self.entry(self.plan, "MG-612")))
        self.refused("MG-612 already in the ledger", d=d)

    def test_prior_ledger_incomplete(self):
        d = copy.deepcopy(self.pre)
        del d["features"][399]
        self.refused("prior ledger is not MG-001..MG-611", d=d)

    def test_prior_ledger_without_amendment(self):
        d = copy.deepcopy(self.pre)
        d["features"].pop()
        self.refused("prior ledger is not MG-001..MG-611", d=d)

    def test_prior_ledger_out_of_order(self):
        d = copy.deepcopy(self.pre)
        d["features"][10], d["features"][11] = d["features"][11], d["features"][10]
        self.refused("prior ledger is not MG-001..MG-611", d=d)

    def test_round4_not_declared(self):
        d = copy.deepcopy(self.pre)
        del d["round4"]
        self.refused("round4 is not declared", d=d)

    def test_duplicate_plan_id(self):
        plan = copy.deepcopy(self.plan)
        i = next(k for k, e in enumerate(plan) if e["id"] == "MG-620")
        plan.insert(i + 1, copy.deepcopy(plan[i]))
        self.refused("MG-620", "duplicate", plan=plan)

    def test_missing_plan_id(self):
        plan = [e for e in self.plan if e["id"] != "MG-630"]
        self.refused("MG-630", "missing", plan=plan)

    def test_out_of_order_plan_ids(self):
        plan = copy.deepcopy(self.plan)
        i = next(k for k, e in enumerate(plan) if e["id"] == "MG-620")
        plan[i], plan[i + 1] = plan[i + 1], plan[i]
        self.refused("MG-620", "order", plan=plan)

    def test_unknown_predecessor(self):
        plan = copy.deepcopy(self.plan)
        self.entry(plan, "MG-620")["predecessors"] = ["MG-999"]
        self.refused("MG-620", "predecessor MG-999", plan=plan)

    def test_later_predecessor(self):
        plan = copy.deepcopy(self.plan)
        self.entry(plan, "MG-620")["predecessors"] = ["MG-630"]
        self.refused("MG-620", "predecessor MG-630", plan=plan)

    def test_missing_dependency_line(self):
        plan = copy.deepcopy(self.plan)
        e = self.entry(plan, "MG-625")
        for k in ("predecessors", "slug", "scope", "acceptance"):
            e.pop(k, None)
        self.refused("MG-625", "dependency line", plan=plan)

    def test_manifest_record_drift(self):
        man = copy.deepcopy(self.manifest)
        man["features"][3]["acceptance"] = "something else"
        self.refused("MG-615", "differs from manifest", man=man)

    def test_manifest_header_drift(self):
        man = copy.deepcopy(self.manifest)
        man["new_count"] = 33
        self.refused("manifest new_count", man=man)

    def test_manifest_format_drift(self):
        man = copy.deepcopy(self.manifest)
        man["format"] = "midigenesis.round4.ledger_append_provenance"
        self.refused("manifest format", man=man)

    def test_extend_never_changes_existing_records(self):
        out, errs = extend5(self.pre)
        self.assertEqual(errs, [])
        for a, b in zip(self.pre["features"], out["features"]):
            self.assertEqual(canon(a), canon(b), a["id"])

    def test_round4_extend_still_builds_29_records(self):
        recs, errs = L.round4_records(self.plan, [f"MG-{i:03d}" for i in range(1, 582)])
        self.assertEqual(errs, [])
        self.assertEqual([r["id"] for r in recs], [f"MG-{i:03d}" for i in range(582, 611)])


class ValidatorScopeTest(unittest.TestCase):
    def setUp(self):
        self.pre, self.post = Fixture.get()

    def test_pre_extend_valid_with_round5_planned(self):
        self.assertEqual(L.declared_total(self.pre), 611)
        self.assertEqual(L.validate(self.pre), [])

    def test_extended_valid(self):
        self.assertEqual(L.declared_total(self.post), 643, "MG-611 is part of the Round 5 baseline, not added again")
        self.assertEqual(L.validate(self.post), [])

    def test_round5_declared_but_not_appended(self):
        d = copy.deepcopy(self.pre)
        d["round5"] = copy.deepcopy(self.post["round5"])
        self.assertIn("feature IDs must be exactly MG-001..MG-643 in order", "\n".join(L.validate(d)))

    def test_appended_without_declaration(self):
        d = copy.deepcopy(self.post)
        del d["round5"]
        self.assertIn("feature IDs must be exactly MG-001..MG-611 in order", "\n".join(L.validate(d)))

    def test_declared_beyond_plan(self):
        d = copy.deepcopy(self.post)
        d["round5"]["new_count"] = 300  # MG-644: the plan now defines MG-001..MG-827
        self.assertIn("declares 911", "\n".join(L.validate(d)))

    def test_round5_record_predecessor_drift(self):
        d = copy.deepcopy(self.post)
        d["features"][620]["predecessors"] = ["MG-612"]
        self.assertIn("differ from plan", "\n".join(L.validate(d)))

    def test_plan_has_six_documents(self):  # MG-644: the Round 5 plan is archived, the active plan is Round 6
        docs = [p.name for p in L.plan_docs()]
        self.assertEqual(docs, ["autocreator-round1.md", "autocreator-round2.md", "autocreator-round3.md",
                                "autocreator-round4.md", "autocreator-round5.md", "autocreator.md"])
        self.assertEqual([e["id"] for e in L.parse_spec()], [f"MG-{i:03d}" for i in range(1, L.round6_planned_last() + 1)])


class BindingTest(unittest.TestCase):
    def test_plan_fallback_matches_extend_spec_path(self):
        pre, post = Fixture.get()
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            p.write_text(json.dumps(pre), encoding="utf-8")
            f, src = speckit_feature.lookup("MG-613", ledger=p)
            self.assertEqual(src, "plan")
            self.assertEqual(f["spec_path"], "specs/613-mg-613-song-craft-research-register")
            p.write_text(json.dumps(post), encoding="utf-8")
            g, src = speckit_feature.lookup("MG-613", ledger=p)
            self.assertEqual(src, "ledger")
            self.assertEqual(g["spec_path"], f["spec_path"])
            self.assertEqual(speckit_feature.lookup("MG-999", ledger=p), (None, "plan"))


class ReportsTest(unittest.TestCase):
    def setUp(self):
        self.pre, self.post = Fixture.get()

    def test_owner_review_title_follows_declared_round(self):
        self.assertEqual(L.render_owner_review(self.pre).splitlines()[0], "# Cumulative owner review (Rounds 1–4)")
        self.assertEqual(L.render_owner_review(self.post).splitlines()[0], "# Cumulative owner review (Rounds 1–5)")

    def test_evidence_index_rounds(self):
        pre = feature_evidence.render(self.pre)
        self.assertIn("| 4 | MG-582..MG-610 |", pre, "pre-extend index unchanged")
        self.assertNotIn("| 5 | MG-612", pre)
        post = feature_evidence.render(self.post)
        self.assertIn("| 4 | MG-582..MG-611 | 30 |", post)
        self.assertIn("| 5 | MG-612..MG-643 | 32 | 0 | pending 32 |", post)
        for fid in R5_IDS:
            self.assertIn(f"| {fid} |", post)

    def test_evidence_index_unchanged_before_extend(self):
        committed = (ROOT / "docs" / "lab" / "engineering" / "reports" / "feature-evidence.md").read_text(encoding="utf-8")
        live = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
        if "round5" in live:
            self.skipTest("repository ledger already extended")
        self.assertEqual(feature_evidence.render(live), committed)

    def test_handoff_both_states(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            for d in (self.pre, self.post):
                p.write_text(json.dumps(d), encoding="utf-8")
                errs, info = handoff_check(ROOT, p)
                self.assertEqual(errs, [], "\n".join(errs))
            self.assertTrue(any("MG-612..MG-643" in i for i in info), info)

    def test_release_readiness_both_states(self):
        # MG-857: the gate is `mg_repo_check release-readiness summary --ledger <file>` (binary from MG_REPO_CHECK_EXE)
        exe = os.environ.get("MG_REPO_CHECK_EXE")
        if not exe:
            self.fail("MG_REPO_CHECK_EXE is not set (run through CTest): release-readiness summary not checked")
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            results = []
            for d in (self.pre, self.post):
                p.write_text(json.dumps(d), encoding="utf-8")
                r = subprocess.run([exe, "release-readiness", "summary", "--root", str(ROOT), "--ledger", str(p)],
                                   capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
                self.assertEqual(r.returncode, 0, r.stderr[-500:])
                g = json.loads(r.stdout)
                self.assertEqual(g["errors"], [], g["errors"][:5])
                results.append(g)
            post_areas = dict(results[1]["areas"])
            self.assertEqual(post_areas.pop("round5", None), "pending")
            self.assertNotIn("round5", results[0]["areas"])
            self.assertEqual(results[0]["areas"], post_areas, "Round 5 records do not change the other areas")

    def test_final_reconciliation_both_states(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            p.write_text(json.dumps(self.pre), encoding="utf-8")
            r = final_reconcile.Reconciler(ROOT, head(), ledger_path=p).run()
            self.assertEqual(r["errors"], [], r["errors"][:5])
            self.assertEqual(r["scope"]["last"], "MG-611")
            last = L.round6_planned_last()  # Round 6 amendments of the id map included
            self.assertEqual(r["planned"]["ids"], f"MG-612..MG-{last:03d}")
            self.assertEqual(r["planned"]["count"], last - 611)
            self.assertEqual(r["rounds"][3]["plan"], "docs/lab/engineering/rounds/archive/autocreator-round4.md")
            self.assertEqual(r["round4"]["ids"], "MG-582..MG-611")
            p.write_text(json.dumps(self.post), encoding="utf-8")
            r = final_reconcile.Reconciler(ROOT, head(), ledger_path=p).run()
            self.assertEqual(r["scope"]["last"], "MG-643")
            self.assertEqual([x["round"] for x in r["rounds"]], [1, 2, 3, 4, 5])
            self.assertEqual([sum(x["states"].values()) for x in r["rounds"]], [136, 165, 280, 30, 32])
            self.assertEqual(r["rounds"][4]["plan"], "docs/lab/engineering/rounds/archive/autocreator-round5.md")
            self.assertEqual(r["rounds"][3]["plan"], "docs/lab/engineering/rounds/archive/autocreator-round4.md")
            self.assertEqual(r["round4"]["ids"], "MG-582..MG-611")
            self.assertIn("round5", r["spec_dirs"])
            # until the lead regenerates the evidence index, only the 32 new IDs are missing from it
            other = [e for e in r["errors"] if not (e["rule"] == "R11" and e["id"] in R5_IDS)]
            self.assertEqual(other, [], other[:5])


if __name__ == "__main__":
    unittest.main(verbosity=2)
