"""MG-644 acceptance: `ledger.py extend --round 6` appends the 184 Round 6 records (MG-644..MG-827) from the active plan
after the 643 existing ones without altering any of them, carries each record's R6 id and proposal-only keys as notes,
refuses every unsafe input without writing, and the ledger-dependent reports work on the 643-record ledger (Round 6
planned) and on an 827-record ledger produced by the extend on a temporary copy.

The repository ledger is never written: every extend runs on a temporary copy (MG_LEDGER_PATH) or in memory. If the
repository ledger is already extended, the tests derive the pre-extend copy by removing the Round 6 records and block.

Round 6 amendment rp178 (`ledger.py amend-round6`, research handoff RP-178): appends exactly MG-828..MG-835 after
MG-827 on temporary copies of the ledger and the active plan, leaves every existing record and block byte-identical,
refuses a second run, refuses before `round6` and once a later round is declared, and maps each record to the R6 id of
the id map and round6_bootstrap.AMENDMENTS."""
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
import final_reconcile  # noqa: E402
import round6_bootstrap as B  # noqa: E402

TOOL = ROOT / "scripts" / "ledger.py"
R6_IDS = [f"MG-{i:03d}" for i in range(644, 828)]
AMEND_IDS = [f"MG-{i:03d}" for i in range(828, 836)]  # amendment rp178
LAST = L.round6_planned_last()  # MG-835 with rp178 only; later amendments of the id map (cpptools, ...) extend it
R6_LAST = f"MG-{LAST:03d}"
AMEND_MANIFEST = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round6" / "ledger-amend-rp178.json"
ACTIVE_PLAN = ROOT / "docs" / "lab" / "engineering" / "autocreator.md"
MANIFEST = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round6" / "ledger-append.json"
ID_MAP = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round6" / "id-map.json"
PROPOSAL_ONLY = ("speckit_prompts", "paper_claims", "theme", "experiments", "evidence_expected", "files", "kind", "cost")


def canon(obj) -> str:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def pre_extend_ledger() -> dict:
    d = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    d["features"] = [f for f in d["features"] if int(f["id"][3:]) <= 643]
    d.pop("round6", None)
    d.pop("round6_amendments", None)  # Round 6 amendment rp178
    if int(str(d.get("current", "MG-001"))[3:]) > 643:
        d["current"] = "MG-643"
    return d


def manifest() -> dict:
    return json.loads(MANIFEST.read_text(encoding="utf-8"))


def head() -> str:
    return subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()


def run(ledger: Path, *args: str, plan: Path | None = None) -> subprocess.CompletedProcess:
    env = dict(os.environ, MG_LEDGER_PATH=str(ledger))
    if plan is not None:
        env["MG_PLAN_PATH"] = str(plan)
    return subprocess.run([sys.executable, "-I", str(TOOL), *args], cwd=ROOT, env=env, capture_output=True,
                          text=True, encoding="utf-8", errors="replace")


def extend6(d, plan=None, man=None, rev=None):
    return L.plan_extend(d, L.parse_spec() if plan is None else plan, manifest() if man is None else man,
                         rev or head(), L.ROUNDS[6])


def expected_notes(entry: dict) -> list:
    out = [f"R6 id: {entry['r6']}"]
    for k in PROPOSAL_ONLY:
        if k in entry:
            v = entry[k]
            out.append(f"R6 proposal {k}: {v if isinstance(v, str) else json.dumps(v, ensure_ascii=False, separators=(',', ':'))}")
    return out


class Fixture:
    cache = None

    @classmethod
    def get(cls):
        if cls.cache is None:
            pre = pre_extend_ledger()
            post, errs = extend6(pre)
            if errs:
                raise AssertionError("simulated extend refused: " + "; ".join(errs))
            amended = post
            for a in L.ROUND6_AMENDMENT_LIST:  # every amendment of the id map, in order
                amended, errs = L.plan_amend6(amended, L.parse_spec(), amend_manifest(a["name"]), head(), a["name"])
                if errs:
                    raise AssertionError(f"simulated amend {a['name']} refused: " + "; ".join(errs))
            cls.cache = (pre, post, amended)
        return copy.deepcopy(cls.cache[0]), copy.deepcopy(cls.cache[1])

    @classmethod
    def amended(cls):
        cls.get()
        return copy.deepcopy(cls.cache[2])


def amend_manifest(name: str = "rp178") -> dict:
    return json.loads((AMEND_MANIFEST.parent / f"ledger-amend-{name}.json").read_text(encoding="utf-8"))


class ExtendCliTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.ledger = self.tmp / "ledger.json"
        self.pre = pre_extend_ledger()
        self.ledger.write_text(json.dumps(self.pre, indent=2) + "\n", encoding="utf-8")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def extend(self, *extra):
        return run(self.ledger, "extend", "--round", "6", "--baseline-rev", "HEAD", *extra)

    def test_extend_appends_184_pending_and_keeps_prior_records(self):  # US2-1, SC-001, SC-002
        before = [canon(f) for f in self.pre["features"]]
        r = self.extend()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("184 records appended (MG-644..MG-827); 643 prior records unchanged", r.stdout)
        d = json.loads(self.ledger.read_text(encoding="utf-8"))
        self.assertEqual(len(d["features"]), 827)
        self.assertEqual([canon(f) for f in d["features"][:643]], before)
        new = d["features"][643:]
        self.assertEqual([f["id"] for f in new], R6_IDS)
        order = {f["id"]: i for i, f in enumerate(d["features"])}
        idmap = {e["mg"]: e for e in json.loads(ID_MAP.read_text(encoding="utf-8"))["features"]}
        for f in new:
            self.assertEqual(f["state"], "pending", f["id"])
            self.assertEqual((f["checks"], f["evidence"], f["attempts"]), ([], [], 0), f["id"])
            self.assertIsNone(f["source_revision"])
            self.assertEqual(f["real_validation"], {"state": "not_applicable"}, f["id"])
            self.assertEqual(f["spec_path"], f"specs/{f['id'][3:]}-{f['slug']}")
            for p in f["predecessors"]:
                self.assertLess(order[p], order[f["id"]], f"{f['id']}: predecessor {p} not earlier")
            self.assertEqual(f["notes"], expected_notes(idmap[f["id"]]), f["id"])
            self.assertTrue(f["notes"][1].startswith("R6 proposal speckit_prompts: docs/lab/round6/prompts.md#r6-"))
        self.assertEqual(new[0]["predecessors"], ["MG-643"])
        self.assertEqual(new[0]["spec_path"], "specs/644-mg-644-round-6-tooling-bootstrap")
        r6 = d["round6"]
        self.assertEqual((r6["baseline_count"], r6["new_count"]), (643, 184))
        self.assertRegex(r6["baseline_revision"], r"^[0-9a-f]{40}$")
        self.assertEqual(r6["plan"], "docs/lab/engineering/autocreator.md")
        self.assertEqual(r6["historical_plan"], "docs/lab/engineering/rounds/archive/autocreator-round5.md")
        self.assertEqual(r6["append_manifest"], "docs/lab/engineering/rounds/round6/ledger-append.json")
        self.assertEqual(r6["owner_plan"], "docs/lab/round6/round6-plan.md")
        digest = hashlib.sha256(canon(self.pre["features"]).encode("utf-8")).hexdigest()
        self.assertEqual(r6["baseline_records_sha256"], digest)
        for k in ("round4", "round5", "current", "schema", "spec", "created_utc"):
            self.assertEqual(canon(d[k]), canon(self.pre[k]), k)
        v = run(self.ledger, "validate")
        self.assertEqual(v.returncode, 0, v.stdout)

    def test_extend_twice_is_refused_and_writes_nothing(self):  # US2-2
        self.assertEqual(self.extend().returncode, 0)
        data = self.ledger.read_bytes()
        r = self.extend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("round6 already declared", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_dry_run_writes_nothing(self):
        data = self.ledger.read_bytes()
        r = self.extend("--dry-run")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("dry run: would append 184 records (MG-644..MG-827); nothing written", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_manifest_drift_refused_without_writing(self):  # US2-3
        m = manifest()
        m["features"][10]["scope"] = "drifted"
        p = self.tmp / "m.json"
        p.write_text(json.dumps(m), encoding="utf-8")
        data = self.ledger.read_bytes()
        r = self.extend("--manifest", str(p))
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("MG-654 differs from manifest (scope)", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_without_round5_refused(self):  # US2-4
        d = copy.deepcopy(self.pre)
        del d["round5"]
        self.ledger.write_text(json.dumps(d), encoding="utf-8")
        data = self.ledger.read_bytes()
        r = self.extend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("round5 is not declared", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_check_manifest(self):  # US2-5, FR-005
        r = run(self.ledger, "extend", "--round", "6", "--check-manifest")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("manifest up to date (184 records)", r.stdout)
        m = manifest()
        self.assertEqual((m["format"], m["historical_count"], m["new_count"], m["cumulative_count"]),
                         ("midigenesis.round6.ledger_append_provenance", 643, 184, 827))
        for k in (4, 5):
            r = run(self.ledger, "extend", "--round", str(k), "--check-manifest")
            self.assertEqual(r.returncode, 0, f"Round {k} manifest still current: " + r.stdout + r.stderr)

    def test_unsupported_round(self):
        r = run(self.ledger, "extend", "--round", "7")
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("4 or 5 or 6", r.stderr)


class ExtendRefusalTest(unittest.TestCase):
    """Pure extend core: every refusal names the problem and never mutates its input."""

    def setUp(self):
        self.pre, self.post = Fixture.get()
        self.plan = L.parse_spec()

    def refused(self, d=None, plan=None, man=None, *needles):
        d = self.pre if d is None else d
        before = canon(d)
        out, errs = extend6(d, plan=plan, man=man)
        self.assertIsNone(out)
        text = "\n".join(errs)
        for n in needles:
            self.assertIn(n, text)
        self.assertEqual(canon(d), before, "input mutated")

    def entry(self, plan, fid):
        return next(e for e in plan if e["id"] == fid)

    def test_missing_id(self):
        plan = [e for e in self.plan if e["id"] != "MG-700"]
        self.refused(None, plan, None, "MG-700 missing from the Round 6 plan")

    def test_duplicate_id(self):
        plan = self.plan + [copy.deepcopy(self.entry(self.plan, "MG-700"))]
        self.refused(None, plan, None, "MG-700 duplicate")

    def test_out_of_order(self):
        plan = copy.deepcopy(self.plan)
        i = next(k for k, e in enumerate(plan) if e["id"] == "MG-700")
        plan[i], plan[i + 1] = plan[i + 1], plan[i]
        self.refused(None, plan, None, "out of order")

    def test_unknown_predecessor(self):
        plan = copy.deepcopy(self.plan)
        self.entry(plan, "MG-700")["predecessors"] = ["MG-999"]
        self.refused(None, plan, None, "MG-700: predecessor MG-999 is unknown or not earlier")

    def test_later_predecessor(self):
        plan = copy.deepcopy(self.plan)
        self.entry(plan, "MG-700")["predecessors"] = ["MG-701"]
        self.refused(None, plan, None, "MG-700: predecessor MG-701")

    def test_round6_block_present(self):
        d = copy.deepcopy(self.pre)
        d["round6"] = {"baseline_count": 643, "new_count": 184}
        self.refused(d, None, None, "round6 already declared")

    def test_id_missing_from_id_map(self):
        cfg = dict(L.ROUNDS[6])
        m = json.loads(ID_MAP.read_text(encoding="utf-8"))
        m["features"] = [e for e in m["features"] if e["mg"] != "MG-700"]
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "id-map.json"
            p.write_text(json.dumps(m), encoding="utf-8")
            cfg["id_map"] = str(p)
            records, errs = L.round_records(self.plan, [f["id"] for f in self.pre["features"]], cfg)
        self.assertEqual(records, [])
        self.assertIn("MG-700 is not in the Round 6 id map", "\n".join(errs))


class PlanAndReportsTest(unittest.TestCase):
    def setUp(self):
        self.pre, self.post = Fixture.get()

    def test_plan_has_six_documents(self):  # FR-003
        docs = [p.name for p in L.plan_docs()]
        self.assertEqual(docs, ["autocreator-round1.md", "autocreator-round2.md", "autocreator-round3.md",
                                "autocreator-round4.md", "autocreator-round5.md", "autocreator.md"])
        self.assertEqual([e["id"] for e in L.parse_spec()], [f"MG-{i:03d}" for i in range(1, LAST + 1)])

    def test_validate_both_states(self):  # US4-1
        self.assertEqual(L.validate(self.pre), [])
        self.assertEqual(L.validate(self.post), [])

    def test_owner_review_skips_proposal_notes(self):  # FR-012
        text = L.render_owner_review(self.post)
        self.assertEqual(text.splitlines()[0], "# Cumulative owner review (Rounds 1–6)")
        self.assertNotIn("R6 proposal", text)
        self.assertNotIn("R6 id:", text)
        pre = L.render_owner_review(self.pre)
        self.assertEqual([l for l in text.splitlines()[1:] if "Rounds" not in l],
                         [l for l in pre.splitlines()[1:] if "Rounds" not in l])

    def test_final_reconciliation_both_states(self):  # T014b, FR-007
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "ledger.json"
            p.write_text(json.dumps(self.pre), encoding="utf-8")
            r = final_reconcile.Reconciler(ROOT, head(), ledger_path=p).run()
            self.assertEqual([e for e in r["errors"] if e["rule"] == "R1"], [], r["errors"][:5])
            self.assertEqual(r["scope"]["last"], "MG-643")
            self.assertEqual(r["planned"]["ids"], f"MG-644..{R6_LAST}")
            self.assertEqual(r["planned"]["plan"], "docs/lab/engineering/autocreator.md")
            self.assertEqual(r["rounds"][4]["plan"], "docs/lab/engineering/rounds/archive/autocreator-round5.md")
            p.write_text(json.dumps(self.post), encoding="utf-8")
            r = final_reconcile.Reconciler(ROOT, head(), ledger_path=p).run()
            self.assertEqual([e for e in r["errors"] if e["rule"] == "R1"], [], r["errors"][:5])
            self.assertEqual(r["scope"]["last"], "MG-827")
            self.assertEqual([x["round"] for x in r["rounds"]], [1, 2, 3, 4, 5, 6])
            self.assertEqual([sum(x["states"].values()) for x in r["rounds"]], [136, 165, 280, 30, 32, 184])
            self.assertEqual(r["rounds"][5]["plan"], "docs/lab/engineering/autocreator.md")
            self.assertEqual(r["round5"]["ids"], "MG-612..MG-643")
            self.assertIn("round6", r["spec_dirs"])
            self.assertEqual(r["planned"]["ids"], f"MG-828..{R6_LAST}")
            self.assertIn("amend-round6", r["planned"]["note"])
            p.write_text(json.dumps(Fixture.amended()), encoding="utf-8")
            r = final_reconcile.Reconciler(ROOT, head(), ledger_path=p).run()
            self.assertEqual([e for e in r["errors"] if e["rule"] == "R1"], [], r["errors"][:5])
            self.assertEqual(r["scope"]["last"], R6_LAST)
            self.assertIn(f"{LAST - 827} amendment record(s) (MG-828..{R6_LAST})", r["scope"]["declared_by"])
            self.assertEqual([sum(x["states"].values()) for x in r["rounds"]], [136, 165, 280, 30, 32, LAST - 643])
            self.assertNotIn("planned", r)


class AmendRound6Test(unittest.TestCase):
    """`ledger.py amend-round6` on temporary copies of the ledger (MG_LEDGER_PATH) and the active plan (MG_PLAN_PATH)."""

    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.ledger = self.tmp / "ledger.json"
        self.plan = self.tmp / "autocreator.md"
        shutil.copyfile(ACTIVE_PLAN, self.plan)
        self.pre, self.post = Fixture.get()
        self.write(self.post)

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def write(self, d):
        self.ledger.write_text(json.dumps(d, indent=2) + "\n", encoding="utf-8")

    def amend(self, *extra):
        return run(self.ledger, "amend-round6", "--amendment", "rp178", *extra, plan=self.plan)

    def test_appends_exactly_eight_and_keeps_existing_records(self):
        before = json.loads(self.ledger.read_text(encoding="utf-8"))
        r = self.amend()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("amended round 6: 8 records appended pending (MG-828..MG-835, amendment rp178); 827 prior "
                      "records unchanged", r.stdout)
        d = json.loads(self.ledger.read_text(encoding="utf-8"))
        self.assertEqual(len(d["features"]), 835)
        self.assertEqual([canon(f) for f in d["features"][:827]], [canon(f) for f in before["features"]])
        self.assertEqual([f["id"] for f in d["features"][:827]], [f["id"] for f in before["features"]])
        for k, v in before.items():
            if k not in ("features", "updated_utc"):
                self.assertEqual(canon(d[k]), canon(v), k)
        self.assertEqual(set(d) - set(before), {"round6_amendments"})
        new = d["features"][827:]
        self.assertEqual([f["id"] for f in new], AMEND_IDS)
        order = {f["id"]: i for i, f in enumerate(d["features"])}
        idmap = {e["mg"]: e for e in json.loads(ID_MAP.read_text(encoding="utf-8"))["features"]}
        pairs = dict((m, r6) for r6, m in B.amendment_pairs())
        for f in new:
            self.assertEqual(f["state"], "pending", f["id"])
            self.assertEqual((f["checks"], f["evidence"], f["attempts"], f["source_revision"]), ([], [], 0, None))
            self.assertEqual(f["real_validation"], {"state": "not_applicable"})
            self.assertEqual(f["spec_path"], f"specs/{f['id'][3:]}-{f['slug']}")
            self.assertEqual(f["notes"], expected_notes(idmap[f["id"]]) + [L.AMENDMENT_NOTE], f["id"])
            self.assertEqual(f["notes"][0], f"R6 id: {pairs[f['id']]}")
            self.assertIn("RP-178", f["notes"][-1])
            for p in f["predecessors"]:
                self.assertLess(order[p], order[f["id"]], f"{f['id']}: predecessor {p} not earlier")
        self.assertEqual(new[0]["predecessors"], ["MG-644", "MG-651", "MG-652"])
        self.assertEqual(new[0]["spec_path"], "specs/828-mg-828-start-screen-connection-explain-local-detection")
        a = d["round6_amendments"]
        self.assertEqual(len(a), 1)
        self.assertEqual((a[0]["name"], a[0]["ids"], a[0]["count"], a[0]["base_count"], a[0]["date"]),
                         ("rp178", "MG-828..MG-835", 8, 827, "2026-12-04"))
        self.assertIn("RP-178", a[0]["provenance"])
        self.assertEqual(a[0]["base_records_sha256"],
                         hashlib.sha256(canon(before["features"]).encode("utf-8")).hexdigest())
        v = run(self.ledger, "validate", plan=self.plan)
        self.assertEqual(v.returncode, 0, v.stdout)
        self.assertIn("ledger valid", v.stdout)

    def test_second_run_refused_and_writes_nothing(self):
        self.assertEqual(self.amend().returncode, 0)
        data = self.ledger.read_bytes()
        r = self.amend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("Round 6 amendment rp178 already applied", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_dry_run_writes_nothing(self):
        data = self.ledger.read_bytes()
        r = self.amend("--dry-run")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("dry run: would append 8 records (MG-828..MG-835) as Round 6 amendment rp178; validator: 0 "
                      "errors; nothing written", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_before_round6_refused(self):
        self.write(self.pre)
        data = self.ledger.read_bytes()
        r = self.amend()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("round6 is not declared", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_check_manifest(self):
        r = self.amend("--check-manifest")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("amendment manifest up to date (8 records)", r.stdout)
        m = amend_manifest()
        self.assertEqual((m["format"], m["amendment"], m["base_count"], m["new_count"], m["cumulative_count"]),
                         ("midigenesis.round6.ledger_amendment_provenance", "rp178", 827, 8, 835))
        r = run(self.ledger, "extend", "--round", "6", "--check-manifest", plan=self.plan)
        self.assertEqual(r.returncode, 0, "the extend manifest of the 184 stays current: " + r.stdout + r.stderr)

    def test_manifest_drift_refused(self):
        m = amend_manifest()
        m["features"][2]["scope"] = "drifted"
        p = self.tmp / "m.json"
        p.write_text(json.dumps(m), encoding="utf-8")
        data = self.ledger.read_bytes()
        r = self.amend("--manifest", str(p))
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("MG-830 differs from the amendment manifest (scope)", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)


class AmendRound6CoreTest(unittest.TestCase):
    def setUp(self):
        self.pre, self.post = Fixture.get()
        self.plan = L.parse_spec()

    def refused(self, d, plan=None, *needles):
        before = canon(d)
        out, errs = L.plan_amend6(d, self.plan if plan is None else plan, amend_manifest(), head(), "rp178")
        self.assertIsNone(out)
        for n in needles:
            self.assertIn(n, "\n".join(errs))
        self.assertEqual(canon(d), before, "input mutated")

    def test_later_round_refused(self):
        d = copy.deepcopy(self.post)
        d["round7"] = {"baseline_count": 827, "new_count": 1}
        self.refused(d, None, "round7 is declared")

    def test_ledger_not_827_refused(self):
        d = copy.deepcopy(self.post)
        d["features"].pop()
        self.refused(d, None, "ledger is not MG-001..MG-827")

    def test_marker_without_records_refused(self):
        d = copy.deepcopy(self.post)
        d["round6_amendments"] = [{"name": "rp178"}]
        self.refused(d, None, "already applied")

    def test_unknown_or_later_predecessor_refused(self):
        plan = copy.deepcopy(self.plan)
        next(e for e in plan if e["id"] == "MG-829")["predecessors"] = ["MG-830"]
        self.refused(copy.deepcopy(self.post), plan, "MG-829: predecessor MG-830 is not in the ledger")

    def test_missing_plan_entry_refused(self):
        plan = [e for e in self.plan if e["id"] != "MG-833"]
        self.refused(copy.deepcopy(self.post), plan, "MG-833 is not defined in the plan")

    def test_mapping_matches_id_map_and_bootstrap(self):
        self.assertEqual(list(L.ROUND6_AMENDMENTS)[:8], AMEND_IDS)
        self.assertEqual(L.ROUND6_AMENDMENT_LIST[0]["ids"], AMEND_IDS)
        self.assertEqual([m for _r6, m in B.amendment_pairs()][:8], AMEND_IDS)
        self.assertEqual([r6 for r6, _m in B.amendment_pairs(B.AMENDMENTS[:1])], [f"R6-{n}" for n in range(252, 260)])
        imap = json.loads(ID_MAP.read_text(encoding="utf-8"))
        got = {e["r6"]: e["mg"] for e in imap["features"]}
        for r6, m in B.amendment_pairs():
            self.assertEqual(got[r6], m)
        self.assertEqual((imap["count"], imap["frozen_count"]), (184 + len(L.ROUND6_AMENDMENTS), 184))
        self.assertEqual(imap["amendments"][0]["name"], L.ROUND6_AMENDMENT["name"])

    def test_no_existing_mg_id_changes(self):
        """The frozen mapping (extend manifest R6 id notes) is kept for every existing R6 id; mg_order would renumber."""
        m = manifest()
        frozen = {next(n for n in f["notes"] if n.startswith("R6 id: "))[7:]: f["id"] for f in m["features"]}
        imap = {e["r6"]: e["mg"] for e in json.loads(ID_MAP.read_text(encoding="utf-8"))["features"]}
        self.assertEqual(len(frozen), 184)
        self.assertEqual({k: imap[k] for k in frozen}, frozen)
        prop = B.load_proposal(B.DEFAULT_PROPOSAL)
        mapping, _es, _deferred, errs = B.prepare_amended(prop, json.loads(ID_MAP.read_text(encoding="utf-8")))
        self.assertEqual(errs, [])
        self.assertEqual({k: mapping[k] for k in frozen}, frozen)
        amended = Fixture.amended()
        self.assertEqual([f["id"] for f in amended["features"][:827]], [f["id"] for f in self.post["features"]])

    def test_validate_amended_state(self):
        d = Fixture.amended()
        self.assertEqual(L.validate(d), [])
        self.assertEqual(L.declared_total(d), LAST)
        self.assertEqual(L.declared_total(self.post), 827)

    def test_missing_amendment_record_after_declaration_rejected(self):
        d = Fixture.amended()
        d["features"].pop()
        self.assertEqual(L.declared_total(d), LAST)
        self.assertIn(f"MG-001..{R6_LAST}", "\n".join(L.validate(d)))

    def test_owner_review_unchanged_by_amendment(self):
        a, b = L.render_owner_review(Fixture.amended()), L.render_owner_review(self.post)
        self.assertEqual(a, b)


if __name__ == "__main__":
    unittest.main(verbosity=2)
