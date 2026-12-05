"""Round 6 amendments in sequence: a second amendment ("cpptools", MG ids after MG-835, R6 ids above the rp178 range
taken from the proposal) applied after rp178 without renumbering anything.

Everything runs on temporary copies: a synthetic proposal (the repository proposal up to the rp178 range plus three
extra R6 ids), the id map, round6-plan.md, the active plan and the ledger. `round6_bootstrap.py amend-apply` writes the
amendment to the plan copies and the id map copy; `ledger.py amend-round6` (MG_LEDGER_PATH, MG_PLAN_PATH,
MG_ID_MAP_PATH) appends it to the ledger copy. Covered: refusals (earlier amendment missing, second run, no R6 ids
yet, unknown name), dry run, idempotence, earlier records and amendment entries unchanged, a missing record after the
declaration rejected, the migration audit on the amended copies, and the pre-amend fixture helpers of the other suites
dropping every amendment block. The repository ledger, plans and id map are never written."""
import copy
import hashlib
import importlib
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
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ledger as L  # noqa: E402
import round6_bootstrap as B  # noqa: E402

TOOL = ROOT / "scripts" / "ledger.py"
# MG-867: the Round 6 migration audit is `mg_repo_check round6-migration` (binary path in MG_REPO_CHECK_EXE)
REPO_CHECK = os.environ.get("MG_REPO_CHECK_EXE", "")
ROUND5_SOURCE_REV = "c74d5ff2c7f9b44a746c947f4c60d25822e3b42e"
PLAN_DOCS = [f"docs/lab/engineering/rounds/archive/autocreator-round{n}.md" for n in range(1, 6)]
AMEND_MANIFEST = "docs/lab/engineering/rounds/round6/ledger-amend-rp178.json"
BOOT = ROOT / "scripts" / "round6_bootstrap.py"
NAME = "cpptools"
EXTRA = 3


def canon(obj) -> str:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def mgid(n: int) -> str:
    return f"MG-{n:03d}"


def synthetic_proposal(prop: dict, keep_last: int, extra: int = EXTRA) -> tuple[dict, list[str]]:
    """The proposal up to R6-<keep_last> (research's later entries dropped) plus `extra` synthetic R6 ids after it."""
    p = copy.deepcopy(prop)
    drop = {f["id"] for f in p["features"] if int(f["id"][3:]) > keep_last}
    p["features"] = [f for f in p["features"] if f["id"] not in drop]
    p["mg_order"] = [i for i in p.get("mg_order") or [] if i not in drop]
    for b in p.get("batches") or []:
        b["features"] = [i for i in b.get("features") or [] if i not in drop]
    p["batches"] = [b for b in p.get("batches") or [] if b["features"]]
    tpl = next(f for f in p["features"] if f["id"] == f"R6-{keep_last}")
    new = []
    for k in range(extra):
        n = keep_last + 1 + k
        f = copy.deepcopy(tpl)
        f.update(id=f"R6-{n}", name=f"Synthetic tooling feature {k + 1}", phase="Round 6 synthetic tooling amendment",
                 slug=f"r6-{n}-synthetic-tooling-{k + 1}", spec_path=f"specs/r6-{n}-synthetic-tooling-{k + 1}",
                 scope=f"Synthetic amendment entry {k + 1} for the amendment-sequence test",
                 acceptance="The amendment sequence test passes",
                 predecessors=(["R6-252"] if k == 0 else [f"R6-{n - 1}", "R6-001"]))
        p["features"].append(f)
        new.append(f["id"])
    p["mg_order"] += new
    p["batches"].append({"index": max((b.get("index") or 0) for b in p["batches"]) + 1, "features": new,
                         "rationale": "synthetic"})
    p["new_count"] = len(p["features"])
    p["cumulative_count"] = p["historical_count"] + len(p["features"])
    return p, new


def run(tool: Path, *args: str, env: dict | None = None) -> subprocess.CompletedProcess:
    return subprocess.run([sys.executable, "-I", str(tool), *args], cwd=ROOT, env=dict(os.environ, **(env or {})),
                          capture_output=True, text=True, encoding="utf-8", errors="replace")


class Setup:
    """Shared copies: the plan documents and id map with cpptools applied, its manifest, and the ledger before and
    after `amend-round6 --amendment cpptools`."""
    cache = None

    @classmethod
    def get(cls) -> dict:
        if cls.cache is not None:
            return cls.cache
        idmap = json.loads(B.ID_MAP.read_text(encoding="utf-8"))
        applied, errs = B.applied_amendments(idmap)
        if errs or [a["name"] for a in applied] != ["rp178"]:
            raise unittest.SkipTest(f"the repository id map lists {[a['name'] for a in applied]}; this suite "
                                    "simulates the second amendment on top of rp178 only")
        ledger = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
        if [x.get("name") for x in ledger.get("round6_amendments") or []] != ["rp178"]:
            raise unittest.SkipTest("the repository ledger does not hold exactly the rp178 amendment")
        rp_last = max(int(r6id[3:]) for r6id, _m in B.amendment_pairs(applied))
        prop, new = synthetic_proposal(B.load_proposal(B.DEFAULT_PROPOSAL), rp_last)
        tmp = Path(tempfile.mkdtemp(prefix="mg-amend-seq-"))
        files = {"id_map": tmp / "id-map.json", "own": tmp / "round6-plan.md", "act": tmp / "autocreator.md",
                 "prop": tmp / "ledger-proposal.json", "manifest": tmp / f"ledger-amend-{NAME}.json",
                 "pre": tmp / "ledger-pre.json"}
        shutil.copyfile(B.ID_MAP, files["id_map"])
        shutil.copyfile(B.ROUND6_PLAN, files["own"])
        shutil.copyfile(B.ACTIVE_PLAN, files["act"])
        files["prop"].write_text(json.dumps(prop, indent=2) + "\n", encoding="utf-8")
        files["pre"].write_text(json.dumps(ledger, indent=2) + "\n", encoding="utf-8")
        before = {k: files[k].read_bytes() for k in ("id_map", "own", "act")}
        written, errs = B.apply_amendment(prop, files["id_map"], files["own"], files["act"])
        if errs:
            raise AssertionError("amend-apply refused: " + "; ".join(errs))
        env = {"MG_PLAN_PATH": str(files["act"]), "MG_ID_MAP_PATH": str(files["id_map"])}
        w = run(TOOL, "amend-round6", "--write-manifest", "--manifest", str(files["manifest"]),
                env=dict(env, MG_LEDGER_PATH=str(files["pre"])))
        if w.returncode:
            raise AssertionError("write-manifest refused: " + w.stdout + w.stderr)
        cls.cache = {"tmp": tmp, "files": files, "env": env, "prop": prop, "new_r6": new, "before": before,
                     "written": written, "ledger": ledger, "write_out": w.stdout,
                     "first": L.ROUND6["last"] + len(L.ROUND6_AMENDMENTS) + 1}
        return cls.cache

    @classmethod
    def cleanup(cls):
        if cls.cache is not None:
            shutil.rmtree(cls.cache["tmp"], ignore_errors=True)
            cls.cache = None


def tearDownModule():
    Setup.cleanup()


class ApplyPlanTest(unittest.TestCase):
    """`round6_bootstrap.py amend-apply` for the second amendment on copies."""

    def setUp(self):
        self.s = Setup.get()
        self.f = self.s["files"]
        self.ids = [mgid(self.s["first"] + k) for k in range(EXTRA)]

    def test_declared_after_rp178_and_open(self):
        names = [a["name"] for a in B.AMENDMENTS]
        self.assertEqual(names[:2], ["rp178", NAME])
        resolved, errs = B.resolve_amendments(self.s["prop"])
        self.assertEqual(errs, [])
        got = dict((a["name"], a["map"]) for a in resolved)
        self.assertEqual(got[NAME], tuple(zip(self.s["new_r6"], self.ids)))  # R6 order, MG ids after MG-835
        self.assertEqual(self.ids[0], "MG-836")

    def test_open_amendment_order_is_r6_order_unless_a_predecessor_is_later(self):
        prop = {"features": [{"id": "R6-300", "predecessors": ["R6-302"]}, {"id": "R6-301", "predecessors": []},
                             {"id": "R6-302", "predecessors": ["R6-001"]}]}
        self.assertEqual(B.r6_dependency_order(["R6-302", "R6-300", "R6-301"], prop), ["R6-301", "R6-302", "R6-300"])
        self.assertEqual(B.r6_dependency_order(self.s["new_r6"], self.s["prop"]), self.s["new_r6"])

    def test_id_map_appended_existing_entries_unchanged(self):
        old = json.loads(self.s["before"]["id_map"])
        cur = json.loads(self.f["id_map"].read_text(encoding="utf-8"))
        self.assertEqual([canon(e) for e in cur["features"][:len(old["features"])]],
                         [canon(e) for e in old["features"]])
        self.assertEqual([(e["r6"], e["mg"]) for e in cur["features"][len(old["features"]):]],
                         list(zip(self.s["new_r6"], self.ids)))
        self.assertEqual(cur["amendments"][0], old["amendments"][0])
        self.assertEqual([(a["name"], a["first"], a["last"], a["count"]) for a in cur["amendments"]][1],
                         (NAME, self.ids[0], self.ids[-1], EXTRA))
        self.assertEqual((cur["count"], cur["frozen_count"]), (old["count"] + EXTRA, old["frozen_count"]))

    def test_plan_documents_appended_only(self):
        for k in ("own", "act"):
            old = self.s["before"][k].decode("utf-8").replace("\r\n", "\n")
            cur = self.f[k].read_text(encoding="utf-8")
            for fid in self.ids:
                self.assertIn(f"#### {fid} — ", cur)
            self.assertIn(f"Round 6 amendment {NAME} ({self.ids[0]}..{self.ids[-1]})", cur)
            if k == "own":
                self.assertTrue(cur.startswith(old.rstrip("\n")), "round6-plan.md: earlier text changed")
        act = self.f["act"].read_text(encoding="utf-8")
        for fid in self.ids:
            self.assertIn(f"| {fid} | ", act)
        self.assertIn("| Round 6 synthetic tooling amendment | 3 |", act)

    def test_second_apply_refused_and_writes_nothing(self):
        data = {k: self.f[k].read_bytes() for k in ("id_map", "own", "act")}
        for name in (None, NAME):
            written, errs = B.apply_amendment(self.s["prop"], self.f["id_map"], self.f["own"], self.f["act"],
                                              name=name)
            self.assertEqual(written, [])
            self.assertTrue(any("already applied" in e for e in errs), errs)
        self.assertEqual({k: self.f[k].read_bytes() for k in data}, data)

    def test_apply_refused_when_rp178_missing(self):
        with tempfile.TemporaryDirectory() as tmp:
            t = Path(tmp)
            m = json.loads(self.s["before"]["id_map"])
            rp = {r for r, _m in B.amendment_pairs(B.AMENDMENTS[:1])}
            m = {k: v for k, v in m.items() if k != "amendments"}
            m["features"] = [e for e in m["features"] if e["r6"] not in rp]
            (t / "id-map.json").write_text(json.dumps(m), encoding="utf-8")
            for k, n in (("own", "round6-plan.md"), ("act", "autocreator.md")):
                (t / n).write_bytes(self.s["before"][k])
            data = (t / "id-map.json").read_bytes()
            written, errs = B.apply_amendment(self.s["prop"], t / "id-map.json", t / "round6-plan.md",
                                              t / "autocreator.md", name=NAME)
            self.assertEqual(written, [])
            self.assertTrue(any("amendment rp178 is not applied" in e for e in errs), errs)
            self.assertEqual((t / "id-map.json").read_bytes(), data)

    def test_apply_refused_without_r6_ids(self):
        prop, _new = synthetic_proposal(self.s["prop"], int(self.s["new_r6"][0][3:]) - 1, extra=0)
        with tempfile.TemporaryDirectory() as tmp:
            t = Path(tmp)
            for k, n in (("id_map", "id-map.json"), ("own", "round6-plan.md"), ("act", "autocreator.md")):
                (t / n).write_bytes(self.s["before"][k])
            written, errs = B.apply_amendment(prop, t / "id-map.json", t / "round6-plan.md", t / "autocreator.md")
            self.assertEqual(written, [])
            self.assertTrue(any(f"amendment {NAME} has no R6 ids in the proposal yet" in e for e in errs), errs)

    def test_unapplied_amendment_ids_named_in_audit(self):
        """Before amend-apply, the new proposal ids are refused with a pointer to the pending amendment."""
        errs = B.prepare_amended(self.s["prop"], json.loads(self.s["before"]["id_map"]))[3]
        self.assertTrue(any(f"proposal R6 id {self.s['new_r6'][0]} has no MG id" in e and
                            f"amend-apply --amendment {NAME}" in e for e in errs), errs)


class AmendLedgerTest(unittest.TestCase):
    """`ledger.py amend-round6` for the second amendment on a ledger copy."""

    def setUp(self):
        self.s = Setup.get()
        self.tmp = Path(tempfile.mkdtemp(prefix="mg-amend-seq-led-"))
        self.ledger = self.tmp / "ledger.json"
        shutil.copyfile(self.s["files"]["pre"], self.ledger)
        self.ids = [mgid(self.s["first"] + k) for k in range(EXTRA)]

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def cli(self, *args):
        return run(TOOL, *args, env=dict(self.s["env"], MG_LEDGER_PATH=str(self.ledger)))

    def amend(self, *extra):
        return self.cli("amend-round6", "--manifest", str(self.s["files"]["manifest"]), *extra)

    def load(self):
        return json.loads(self.ledger.read_text(encoding="utf-8"))

    def test_manifest_written_for_the_next_amendment(self):
        m = json.loads(self.s["files"]["manifest"].read_text(encoding="utf-8"))
        n = len(self.s["ledger"]["features"])
        self.assertEqual((m["amendment"], m["base_count"], m["new_count"], m["cumulative_count"]),
                         (NAME, n, EXTRA, n + EXTRA))
        self.assertEqual([f["id"] for f in m["features"]], self.ids)
        r = self.amend("--check-manifest", "--amendment", NAME)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_dry_run_writes_nothing(self):
        data = self.ledger.read_bytes()
        r = self.amend("--dry-run")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(f"dry run: would append {EXTRA} records ({self.ids[0]}..{self.ids[-1]}) as Round 6 amendment "
                      f"{NAME}", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)

    def test_appends_after_rp178_and_keeps_earlier_records(self):
        before = self.load()
        r = self.amend("--amendment", NAME)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(f"amended round 6: {EXTRA} records appended pending ({self.ids[0]}..{self.ids[-1]}, amendment "
                      f"{NAME}); {len(before['features'])} prior records unchanged", r.stdout)
        d = self.load()
        n = len(before["features"])
        self.assertEqual([canon(f) for f in d["features"][:n]], [canon(f) for f in before["features"]])
        self.assertEqual([f["id"] for f in d["features"][n:]], self.ids)
        for k, v in before.items():
            if k not in ("features", "updated_utc", "round6_amendments"):
                self.assertEqual(canon(d[k]), canon(v), k)
        a = d["round6_amendments"]
        self.assertEqual(canon(a[:-1]), canon(before["round6_amendments"]))  # rp178 entry unchanged
        self.assertEqual((a[-1]["name"], a[-1]["ids"], a[-1]["count"], a[-1]["base_count"]),
                         (NAME, f"{self.ids[0]}..{self.ids[-1]}", EXTRA, n))
        self.assertEqual(a[-1]["manifest"], f"docs/lab/engineering/rounds/round6/ledger-amend-{NAME}.json")
        self.assertEqual(a[-1]["base_records_sha256"],
                         hashlib.sha256(canon(before["features"]).encode("utf-8")).hexdigest())
        order = {f["id"]: i for i, f in enumerate(d["features"])}
        for f in d["features"][n:]:
            self.assertEqual(f["state"], "pending")
            self.assertTrue(f["notes"][0].startswith("R6 id: R6-"), f["notes"])
            self.assertTrue(f["notes"][-1].startswith(f"R6 amendment {NAME}: "), f["notes"])
            for p in f["predecessors"]:
                self.assertLess(order[p], order[f["id"]])
        self.assertEqual(d["features"][n]["predecessors"], ["MG-828"])
        v = self.cli("validate")
        self.assertEqual(v.returncode, 0, v.stdout + v.stderr)
        self.assertIn("ledger valid", v.stdout)

    def test_second_run_refused_idempotent(self):
        self.assertEqual(self.amend("--amendment", NAME).returncode, 0)
        data = self.ledger.read_bytes()
        for extra in (("--amendment", NAME), (), ("--dry-run",), ("--amendment", "rp178")):
            r = self.amend(*extra)
            self.assertEqual(r.returncode, 1, r.stdout)
            self.assertIn("already applied", r.stdout)
            self.assertEqual(self.ledger.read_bytes(), data)

    def test_refused_when_rp178_missing(self):
        d = self.load()
        rp = set(L.ROUND6_AMENDMENT_LIST[0]["ids"])
        d["features"] = [f for f in d["features"] if f["id"] not in rp]
        d.pop("round6_amendments")
        self.ledger.write_text(json.dumps(d, indent=2) + "\n", encoding="utf-8")
        data = self.ledger.read_bytes()
        r = self.amend("--amendment", NAME)
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("Round 6 amendment rp178 (MG-828..MG-835) is not in the ledger; apply it first", r.stdout)
        self.assertEqual(self.ledger.read_bytes(), data)
        target, errs = L.select_amendment(d, None, L.round6_amendments(self.s["files"]["id_map"]))
        self.assertEqual((target or {}).get("name"), "rp178", errs)  # the default is the first missing one

    def test_unknown_amendment_refused(self):
        r = self.amend("--amendment", "nosuch")
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("Round 6 amendment nosuch is not in the id map", r.stdout)

    def test_missing_record_after_declaration_rejected(self):
        self.assertEqual(self.amend("--amendment", NAME).returncode, 0)
        d = self.load()
        last = d["features"][-1]["id"]
        self.assertEqual(last, self.ids[-1])
        self.assertEqual(L.declared_total(d), len(d["features"]))
        d["features"].pop()
        self.assertEqual(L.declared_total(d), len(d["features"]) + 1)  # declared by the ledger's own entry
        self.ledger.write_text(json.dumps(d, indent=2) + "\n", encoding="utf-8")
        v = self.cli("validate")
        self.assertNotEqual(v.returncode, 0, v.stdout)
        self.assertIn(f"MG-001..{last}", v.stdout)

    def test_migration_audit_on_amended_copies(self):
        if not REPO_CHECK:
            self.skipTest("MG_REPO_CHECK_EXE not set (run through ctest)")
        self.assertEqual(self.amend("--amendment", NAME).returncode, 0)
        d = self.load()
        src = subprocess.run(["git", "show", f"{ROUND5_SOURCE_REV}:autocreator.md"], cwd=ROOT, capture_output=True)
        base = subprocess.run(["git", "show", f"{d['round6']['baseline_revision']}:.autonomy/ledger.json"], cwd=ROOT,
                              capture_output=True)
        if src.returncode or base.returncode:
            self.skipTest("git history unavailable")
        f = self.s["files"]
        work = Path(tempfile.mkdtemp(prefix="mg-amend-seq-audit-"))
        self.addCleanup(shutil.rmtree, work, True)
        (work / "src.md").write_bytes(src.stdout)
        (work / "base.json").write_bytes(base.stdout)

        def audit(ledger, manifests=(str(ROOT / AMEND_MANIFEST), str(f["manifest"]))):
            lp = work / "ledger.json"
            lp.write_text(json.dumps(ledger, indent=2) + "\n", encoding="utf-8")
            args = [REPO_CHECK, "round6-migration", "--root", str(ROOT), "--ledger", str(lp), "--id-map",
                    str(f["id_map"]), "--proposal", str(f["prop"]), "--round6-plan", str(f["own"]),
                    "--plans", *[str(ROOT / p) for p in PLAN_DOCS], str(f["act"]),
                    "--round5-source", str(work / "src.md"), "--baseline-ledger", str(work / "base.json"),
                    "--no-validators", "--no-paths"]
            for m in manifests:
                args += ["--amend-manifest", m]
            r = subprocess.run(args, cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
            problems = [line[6:] for line in r.stdout.splitlines() if line.startswith("FAIL: ")]
            return r, problems

        r, problems = audit(d)
        self.assertEqual(problems, [], r.stdout)
        n = len(d["features"])
        self.assertIn(f"state: amended ({n} records MG-001..{mgid(n)}; amendment rp178 MG-828..MG-835, amendment "
                      f"{NAME} {self.ids[0]}..{self.ids[-1]})", r.stdout)
        r, problems = audit(self.s["ledger"])  # the ledger before amend-round6: cpptools planned
        self.assertEqual(problems, [], r.stdout)
        self.assertIn(f"{self.ids[0]}..{self.ids[-1]} planned", r.stdout)
        bad = copy.deepcopy(d)
        bad["round6_amendments"] = bad["round6_amendments"][::-1]
        self.assertTrue(any("round6_amendments" in p for p in audit(bad)[1]))
        self.assertTrue(any(f"ledger-amend-{NAME}.json not given" in p
                            for p in audit(d, (str(ROOT / AMEND_MANIFEST),))[1]))


class PreAmendHelpersTest(unittest.TestCase):
    """The other suites derive their pre-extend ledgers from the repository ledger: with several amendments applied
    they must drop every amendment block and record."""

    MODULES = ("test_ledger_extend", "test_ledger_extend_round5", "test_ledger_extend_round6")

    def test_helpers_drop_every_amendment_block(self):
        s = Setup.get()
        # the two-amendment ledger, built through the CLI (plan copy and id map copy)
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / ".autonomy").mkdir()
            led = root / ".autonomy" / "ledger.json"
            shutil.copyfile(s["files"]["pre"], led)
            r = run(TOOL, "amend-round6", "--amendment", NAME, "--manifest", str(s["files"]["manifest"]),
                    env=dict(s["env"], MG_LEDGER_PATH=str(led)))
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            amended = json.loads(led.read_text(encoding="utf-8"))
            self.assertEqual([x["name"] for x in amended["round6_amendments"]], ["rp178", NAME])
            for name in self.MODULES:
                mod = importlib.import_module(name)
                saved = mod.ROOT
                mod.ROOT = root
                try:
                    pre = mod.pre_extend_ledger()
                finally:
                    mod.ROOT = saved
                self.assertNotIn("round6_amendments", pre, name)
                self.assertNotIn("round6", pre, name)
                self.assertTrue(all(int(f["id"][3:]) <= 643 for f in pre["features"]), name)


if __name__ == "__main__":
    unittest.main(verbosity=2)
