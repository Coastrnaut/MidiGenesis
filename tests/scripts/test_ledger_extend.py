"""MG-582 acceptance: `ledger.py extend --round 4` appends the 29 Round 4 records from the active plan without altering
any existing record, refuses every unsafe input without writing, and every ledger-dependent checker passes both on the
581-record ledger (Round 4 planned) and on a 610-record ledger produced by the extend on a temporary copy.

The repository ledger is never written: every extend runs on a temporary copy (MG_LEDGER_PATH) or in memory. If the
repository ledger is already extended, the tests derive the pre-extend copy by removing the Round 4 records and block."""
import copy
import hashlib
import json
import os
import re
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

TOOL = ROOT / "scripts" / "ledger.py"
R4_IDS = [f"MG-{i:03d}" for i in range(582, 611)]
REAL4 = {"MG-607", "MG-608", "MG-609"}


def canon(obj) -> str:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def pre_extend_ledger() -> dict:
    d = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    d["features"] = [f for f in d["features"] if int(f["id"][3:]) <= 581]
    d.pop("round4", None)
    d.pop("round5", None)  # MG-612: the live ledger may already declare Round 5 (MG-612..MG-643)
    d.pop("round6", None)  # MG-644: and Round 6 (MG-644..MG-827)
    d.pop("round6_amendments", None)  # Round 6 amendment rp178
    # the live ledger may already point at a Round 4 feature; before the extend the current feature must be a
    # pre-Round-4 one
    if int(str(d.get("current", "MG-001"))[3:]) > 581:
        d["current"] = "MG-301"
    return d


def manifest() -> dict:
    return json.loads((ROOT / "docs" / "lab" / "engineering" / "rounds" / "round4" / "ledger-append.json").read_text(encoding="utf-8"))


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


class Fixture:
    """One simulated extend (in memory) shared by the read-only test classes."""
    cache = None

    @classmethod
    def get(cls):
        if cls.cache is None:
            pre = pre_extend_ledger()
            post, errs = L.plan_extend(pre, L.parse_spec(), manifest(), head())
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
        return run(self.ledger, "extend", "--round", "4", "--baseline-rev", "HEAD", *extra)

    def test_extend_appends_29_pending_and_keeps_prior_records(self):
        before = [canon(f) for f in self.pre["features"]]
        r = self.extend()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("29 records appended (MG-582..MG-610); 581 prior records unchanged", r.stdout)
        d = json.loads(self.ledger.read_text(encoding="utf-8"))
        self.assertEqual(len(d["features"]), 610)
        self.assertEqual([canon(f) for f in d["features"][:581]], before)
        new = d["features"][581:]
        self.assertEqual([f["id"] for f in new], R4_IDS)
        for f in new:
            self.assertEqual(f["state"], "pending", f["id"])
            self.assertEqual((f["checks"], f["evidence"], f["notes"]), ([], [], []), f["id"])
            self.assertIsNone(f["source_revision"])
            self.assertEqual(f["spec_path"], f"specs/{f['id'][3:]}-{f['slug']}")
            self.assertEqual(f["next_action"], "bind feature and execute actual SpecKit workflow")
            self.assertEqual(list(f), list(self.pre["features"][-1]), "same field set and order as Round 3 records")
            self.assertFalse(f["scope"].endswith(".") or f["acceptance"].endswith("."), f["id"])
            want = "pending" if f["id"] in REAL4 else "not_applicable"
            self.assertEqual(f["real_validation"]["state"], want, f["id"])
        self.assertEqual(new[0]["predecessors"], ["MG-581"])
        for a, b in zip(new, new[1:]):
            self.assertEqual(b["predecessors"], [a["id"]])
        r4 = d["round4"]
        self.assertEqual((r4["baseline_count"], r4["new_count"]), (581, 29))
        # HEAD may move while the suite runs (other sessions commit to the shared checkout): the baseline must be
        # the HEAD captured at extend time, i.e. a full commit id that is HEAD or one of its ancestors.
        assert_head_or_ancestor(self, r4["baseline_revision"])
        self.assertEqual(r4["historical_plan"], "docs/lab/engineering/rounds/archive/autocreator-round3.md")
        self.assertEqual(r4["append_manifest"], "docs/lab/engineering/rounds/round4/ledger-append.json")
        digest = hashlib.sha256(canon(self.pre["features"]).encode("utf-8")).hexdigest()
        self.assertEqual(r4["baseline_records_sha256"], digest)
        for k in ("round2", "round3", "current", "schema", "spec", "created_utc"):
            self.assertEqual(canon(d[k]), canon(self.pre[k]), k)
        self.assertEqual(run(self.ledger, "validate").returncode, 0)

    def test_extend_twice_is_refused_and_writes_nothing(self):
        self.assertEqual(self.extend().returncode, 0)
        data = self.ledger.read_bytes()
        r = self.extend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("round4 already declared", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_dry_run_writes_nothing(self):
        data = self.ledger.read_bytes()
        r = self.extend("--dry-run")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("dry run: would append 29 records (MG-582..MG-610); nothing written", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_refusal_writes_nothing(self):
        self.pre["features"].pop(400)
        self.ledger.write_text(json.dumps(self.pre), encoding="utf-8")
        data = self.ledger.read_bytes()
        r = self.extend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("REFUSED", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)
        self.assertFalse(self.ledger.with_suffix(".json.tmp").exists())

    def test_unsupported_round(self):
        r = run(self.ledger, "extend", "--round", "7")  # MG-644: rounds 4, 5 and 6 are supported
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_manifest_check_and_write(self):
        r = run(self.ledger, "extend", "--round", "4", "--check-manifest")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        m = manifest()
        m["features"][5]["scope"] = "drifted"
        p = self.tmp / "m.json"
        p.write_text(json.dumps(m), encoding="utf-8")
        r = run(self.ledger, "extend", "--round", "4", "--check-manifest", "--manifest", str(p))
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("STALE", r.stdout)
        r = run(self.ledger, "extend", "--round", "4", "--write-manifest", "--manifest", str(p))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(canon(json.loads(p.read_text(encoding="utf-8"))), canon(manifest()))


class ExtendRefusalTest(unittest.TestCase):
    """Pure extend core: every refusal names the problem and never mutates its input."""

    def setUp(self):
        self.pre = pre_extend_ledger()
        self.plan = L.parse_spec()
        self.manifest = manifest()

    def refused(self, *needles, d=None, plan=None, man=None):
        d = self.pre if d is None else d
        before = canon(d)
        out, errs = L.plan_extend(d, self.plan if plan is None else plan, self.manifest if man is None else man, head())
        self.assertIsNone(out)
        self.assertTrue(errs, "expected a refusal")
        text = "\n".join(errs)
        for n in needles:
            self.assertIn(n, text)
        self.assertEqual(canon(d), before, "input ledger must not change")

    def entry(self, plan, fid):
        return next(e for e in plan if e["id"] == fid)

    def test_simulated_extend_ok(self):
        out, errs = L.plan_extend(self.pre, self.plan, self.manifest, head())
        self.assertEqual(errs, [])
        self.assertEqual(len(out["features"]), 610)

    def test_round4_block_present(self):
        d = copy.deepcopy(self.pre)
        d["round4"] = {"baseline_count": 581, "new_count": 29}
        self.refused("round4 already declared", d=d)

    def test_round4_record_already_in_ledger(self):
        d = copy.deepcopy(self.pre)
        d["features"].append(L.build_record(self.entry(self.plan, "MG-582")))
        self.refused("MG-582 already in the ledger", d=d)

    def test_prior_ledger_incomplete(self):
        d = copy.deepcopy(self.pre)
        del d["features"][399]
        self.refused("prior ledger is not MG-001..MG-581", d=d)

    def test_prior_ledger_out_of_order(self):
        d = copy.deepcopy(self.pre)
        d["features"][10], d["features"][11] = d["features"][11], d["features"][10]
        self.refused("prior ledger is not MG-001..MG-581", d=d)

    def test_duplicate_plan_id(self):
        plan = copy.deepcopy(self.plan)
        i = next(k for k, e in enumerate(plan) if e["id"] == "MG-590")
        plan.insert(i + 1, copy.deepcopy(plan[i]))
        self.refused("MG-590", "duplicate", plan=plan)

    def test_missing_plan_id(self):
        plan = [e for e in self.plan if e["id"] != "MG-600"]
        self.refused("MG-600", "missing", plan=plan)

    def test_out_of_order_plan_ids(self):
        plan = copy.deepcopy(self.plan)
        i = next(k for k, e in enumerate(plan) if e["id"] == "MG-590")
        plan[i], plan[i + 1] = plan[i + 1], plan[i]
        self.refused("MG-590", "order", plan=plan)

    def test_unknown_predecessor(self):
        plan = copy.deepcopy(self.plan)
        self.entry(plan, "MG-590")["predecessors"] = ["MG-999"]
        self.refused("MG-590", "predecessor MG-999", plan=plan)

    def test_later_predecessor(self):
        plan = copy.deepcopy(self.plan)
        self.entry(plan, "MG-590")["predecessors"] = ["MG-600"]
        self.refused("MG-590", "predecessor MG-600", plan=plan)

    def test_missing_dependency_line(self):
        plan = copy.deepcopy(self.plan)
        e = self.entry(plan, "MG-595")
        for k in ("predecessors", "slug", "scope", "acceptance"):
            e.pop(k, None)
        self.refused("MG-595", "dependency line", plan=plan)

    def test_manifest_record_drift(self):
        man = copy.deepcopy(self.manifest)
        man["features"][3]["acceptance"] = "something else"
        self.refused("MG-585", "differs from manifest", man=man)

    def test_manifest_header_drift(self):
        man = copy.deepcopy(self.manifest)
        man["new_count"] = 30
        self.refused("manifest new_count", man=man)

    def test_extend_never_changes_existing_records(self):
        out, errs = L.plan_extend(self.pre, self.plan, self.manifest, head())
        self.assertEqual(errs, [])
        for a, b in zip(self.pre["features"], out["features"]):
            self.assertEqual(canon(a), canon(b), a["id"])

    def test_uncommitted_repository_ledger_detected(self):
        repo = ROOT / ".autonomy" / "ledger.json"
        self.assertTrue(L.uncommitted_change(repo, '{"a": 1}\n', '{"a": 2}\n'))
        self.assertFalse(L.uncommitted_change(repo, '{"a": 1}\r\n', '{"a": 1}\n'))
        self.assertTrue(L.uncommitted_change(repo, '{"a": 1}\n', None))
        self.assertFalse(L.uncommitted_change(Path(tempfile.gettempdir()) / "x.json", '{"a": 1}', '{"a": 2}'))


class ValidatorScopeTest(unittest.TestCase):
    def setUp(self):
        self.pre, self.post = Fixture.get()

    def errors(self, d):
        return L.validate(d)

    def test_pre_extend_valid_with_round4_planned(self):
        self.assertEqual(L.declared_total(self.pre), 581)
        self.assertEqual(self.errors(self.pre), [])

    def test_extended_valid(self):
        self.assertEqual(L.declared_total(self.post), 610)
        self.assertEqual(self.errors(self.post), [])

    def test_round4_declared_but_not_appended(self):
        d = copy.deepcopy(self.pre)
        d["round4"] = copy.deepcopy(self.post["round4"])
        self.assertIn("feature IDs must be exactly MG-001..MG-610 in order", "\n".join(self.errors(d)))

    def test_appended_without_declaration(self):
        d = copy.deepcopy(self.post)
        del d["round4"]
        self.assertIn("feature IDs must be exactly MG-001..MG-581 in order", "\n".join(self.errors(d)))

    def test_declared_beyond_plan(self):
        d = copy.deepcopy(self.post)
        d["round4"]["new_count"] = 300  # MG-644: the plan now defines MG-001..MG-827
        self.assertIn("declares 881", "\n".join(self.errors(d)))

    def test_round4_record_predecessor_drift(self):
        d = copy.deepcopy(self.post)
        d["features"][590]["predecessors"] = ["MG-582"]
        self.assertIn("differ from plan", "\n".join(self.errors(d)))


MG_LEDGER = os.environ.get("MG_LEDGER", "")
PLAN_583 = ("**Dependency:** MG-582. **Spec slug:** mg-583-ai-first-onboarding-research. **Scope:** s. "
            "**Acceptance:** a.")
SPEC_583 = "specs/583-mg-583-ai-first-onboarding-research"


@unittest.skipUnless(MG_LEDGER, "MG_LEDGER is not set: the binding cases run `mg_ledger bind` (MG-840); CTest passes "
                                "the binary path in MG_LEDGER")
class BindingTest(unittest.TestCase):
    """MG-840 (R6-264): the binding cases run `mg_ledger bind` (the C++ binding command) on scratch roots
    (a copy of Spec Kit's .specify/, the given ledger and plan documents); the repository is never written."""

    def root(self, tmp, name, ledger, plans=None):
        root = Path(tmp) / name
        spk = ROOT / ".specify"
        shutil.copytree(spk / "scripts", root / ".specify" / "scripts", ignore=shutil.ignore_patterns("__pycache__"))
        for sub in ("templates", "memory"):
            shutil.copytree(spk / sub, root / ".specify" / sub)
        for f in ("init-options.json", "integration.json"):
            if (spk / f).is_file():
                shutil.copy2(spk / f, root / ".specify" / f)
        (root / ".autonomy").mkdir(parents=True)
        (root / ".autonomy" / "ledger.json").write_text(json.dumps(ledger, indent=2) + "\n", encoding="utf-8")
        if plans is None:  # the repository's plan documents
            eng = ROOT / "docs" / "lab" / "engineering"
            for src in [eng / "autocreator.md", *sorted((eng / "rounds").glob("round*/round*-plan.md"))]:
                dest = root / src.relative_to(ROOT)
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(src, dest)
        else:
            for rel, text in plans.items():
                (root / rel).parent.mkdir(parents=True, exist_ok=True)
                (root / rel).write_text(text, encoding="utf-8")
        return root

    def bind(self, root, fid):
        env = {k: v for k, v in os.environ.items()
               if k not in ("MG_LEDGER_PATH", "MG_PLAN_PATH", "SPECIFY_INIT_DIR", "SPECIFY_FEATURE")}
        env["MG_LEDGER_NOW"] = "2026-12-05T00:00:00+00:00"
        env["MG_PYTHON"] = sys.executable
        return subprocess.run([MG_LEDGER, "--root", str(root), "bind", fid], cwd=root, env=env, capture_output=True,
                              text=True)

    def test_plan_fallback_matches_extend_spec_path(self):
        pre, post = Fixture.get()
        with tempfile.TemporaryDirectory() as tmp:
            r = self.bind(self.root(tmp, "pre", pre), "MG-583")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            lines = r.stdout.splitlines()
            self.assertIn(f"MG-583 is not in the ledger yet; binding from its plan entry ({SPEC_583})", lines)
            self.assertIn(f"bound {SPEC_583}", lines)
            g = next(x for x in post["features"] if x["id"] == "MG-583")
            self.assertEqual(g["spec_path"], SPEC_583)
            root = self.root(tmp, "post", post)
            r = self.bind(root, "MG-583")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertNotIn("not in the ledger yet", r.stdout)
            self.assertIn(f"bound {g['spec_path']}", r.stdout.splitlines())
            r = self.bind(root, "MG-999")
            self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_both_heading_separators_accepted(self):
        with tempfile.TemporaryDirectory() as tmp:
            for name, sep in (("hyphen", "-"), ("emdash", "—")):
                plan = f"# Plan\n\n#### MG-583 {sep} AI-first onboarding research\n\n{PLAN_583}\n"
                root = self.root(tmp, name, {"features": []}, {"docs/lab/engineering/autocreator.md": plan})
                r = self.bind(root, "MG-583")
                self.assertEqual(r.returncode, 0, name + ": " + r.stdout + r.stderr)
                self.assertIn(f"MG-583 is not in the ledger yet; binding from its plan entry ({SPEC_583})",
                              r.stdout.splitlines(), name)

    def test_unknown_id_exits_2(self):
        with tempfile.TemporaryDirectory() as tmp:
            led = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
            root = self.root(tmp, "repo", led)
            r = self.bind(root, "MG-999")
            self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
            self.assertIn("unknown feature MG-999", r.stderr)
            self.assertFalse((root / "specs").exists())
            self.assertFalse((root / ".specify" / "feature.json").exists())


class ReportsTest(unittest.TestCase):
    def setUp(self):
        self.pre, self.post = Fixture.get()

    def test_owner_review_title_follows_declared_round(self):
        self.assertEqual(L.render_owner_review(self.pre).splitlines()[0], "# Cumulative owner review (Rounds 1–3)")
        self.assertEqual(L.render_owner_review(self.post).splitlines()[0], "# Cumulative owner review (Rounds 1–4)")

    def test_evidence_index_rounds_table_only_when_declared(self):
        pre = feature_evidence.render(self.pre)
        self.assertNotIn("| Round | IDs |", pre)
        post = feature_evidence.render(self.post)
        self.assertIn("| Round | IDs |", post)
        self.assertIn("| 4 | MG-582..MG-610 | 29 | 0 | pending 29 |", post)
        for fid in R4_IDS:
            self.assertIn(f"| {fid} |", post)

    def test_handoff_scoped_to_round3(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            for d in (self.pre, self.post):
                p.write_text(json.dumps(d), encoding="utf-8")
                errs, info = handoff_check(ROOT, p)
                # MG-610: the Round 4 handoff rules (H10..H12) check docs/lab/engineering/rounds/round4/handoff.md against the live Round 4
                # states; this synthetic post-extend ledger (all 29 pending) is only about the Round 3 scope
                errs = [e for e in errs if not re.match(r"ERROR H1[0-2] ", e)]
                self.assertEqual(errs, [], "\n".join(errs))
            self.assertTrue(any("MG-582..MG-610" in i for i in info), info)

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
            # MG-610: the Round 4 records add one area (round4, pending while they are) and change no other area
            post_areas = dict(results[1]["areas"])
            self.assertEqual(post_areas.pop("round4", None), "pending")
            self.assertNotIn("round4", results[0]["areas"])
            self.assertEqual(results[0]["areas"], post_areas, "Round 4 records do not change the other areas")

    def test_final_reconciliation_both_states(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            p.write_text(json.dumps(self.pre), encoding="utf-8")
            rec = final_reconcile.Reconciler(ROOT, head(), ledger_path=p)
            r = rec.run()
            self.assertEqual(r["errors"], [], r["errors"][:5])
            self.assertEqual(r["scope"]["last"], "MG-581")
            # MG-611 owner amendment and, since MG-612, the Round 5 plan entries are planned too
            last = L.round6_planned_last()  # Round 6 amendments of the id map included
            self.assertEqual(r["planned"]["ids"], f"MG-582..MG-{last:03d}")
            self.assertEqual(r["planned"]["count"], last - 581)
            p.write_text(json.dumps(self.post), encoding="utf-8")
            r = final_reconcile.Reconciler(ROOT, head(), ledger_path=p).run()
            self.assertEqual(r["scope"]["last"], "MG-610")
            self.assertEqual([x["round"] for x in r["rounds"]], [1, 2, 3, 4])
            self.assertEqual([sum(x["states"].values()) for x in r["rounds"]], [136, 165, 280, 29])
            self.assertEqual(r["rounds"][3]["plan"], "docs/lab/engineering/rounds/archive/autocreator-round4.md")  # MG-612
            self.assertEqual(r["rounds"][2]["plan"], "docs/lab/engineering/rounds/archive/autocreator-round3.md")
            # until the lead regenerates the evidence index, only the 29 new IDs are missing from it
            other = [e for e in r["errors"] if not (e["rule"] == "R11" and e["id"] in R4_IDS)]
            self.assertEqual(other, [], other[:5])


if __name__ == "__main__":
    unittest.main(verbosity=2)
