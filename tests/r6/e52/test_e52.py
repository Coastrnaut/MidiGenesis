"""research.r6_e52 (MG-809, R6-180 pre-build): the E52 key-estimation analysis. analyze() runs on a simulated studio
CLI over the committed development split (key passages and contradiction cases, version 1 fixtures) with planted
estimators; the registered entry then runs through the repository's runner on a planted root with the slot's binaries,
bounded to two passages per class (a dry run, never of record; the method gate is shown refusing first, then a planted
validated-methods file lets the analysis run). Offline only; the test split and out/r6-holdout are never read."""
import ast
import importlib.util
import json
import os
import math
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-937 (B2, the platform plan M2): the pre-migration analysis from the oracle export (tests/evidence/entries/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e52" / "analysis.py"
DEV = "tests/r6/theory/fixtures/dev"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import run_experiment as RE  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)


def load():
    spec = importlib.util.spec_from_file_location("e52_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def key_obj(k):
    return None if k is None else {"tonic": k["tonic_pc"], "mode": k["mode"]}


class Sim:
    """A simulated `studio theory key`: every estimator returns the first acceptable key (null when none), with
    planted behaviour: shipped_follows / notes_follows (answer the chord-map key on contradiction cases), miss (number
    of K1 passages where notes_only answers a wrong key), refuse_as (the as profile is refused), commands."""

    def __init__(self, tmp, shipped_follows=False, notes_follows=False, miss=0, refuse_as=True, commands=True):
        self.root, self.out_dir = EP.REPO, tmp / "out"
        self.out_dir.mkdir()
        self.shipped_follows, self.notes_follows, self.miss = shipped_follows, notes_follows, miss
        self.refuse_as, self.commands = refuse_as, commands
        self.calls, self.excluded, self.missed = [], [], set()
        self.labels = {}
        for p in (EP.REPO / DEV).glob("*.label.json"):
            lab = json.loads(p.read_text(encoding="utf-8"))
            for f in (lab["files"].get("mgl"), lab["files"]["smf"]):
                if f:
                    self.labels[f] = lab

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            ids = ["theory key", "theory check"] if self.commands else ["info"]
            return 0, {"ok": True, "result": {"commands": [{"id": i} for i in ids]}}
        assert args[:2] == ["theory", "key"]
        mode, profile = args[args.index("--mode") + 1], args[args.index("--profile") + 1]
        if profile == "as" and self.refuse_as:
            return 2, {"ok": False, "error": {"code": "key.unknown_option", "message": "as is not verified (MG-876)"}}
        lab = self.labels[Path(args[args.index("--input") + 1]).name]
        acc = lab["expected"][0]["evidence"]["acceptable"]
        key = key_obj(acc[0]) if acc else None
        con = lab["construction"]
        follows = self.shipped_follows if mode == "shipped" else self.notes_follows
        if lab["kind"] == "contradiction" and follows:
            key = key_obj(con["chord_map_key"])
        if mode == "notes_only" and con.get("key_class") == "K1" and key and \
                (lab["passage_id"] in self.missed or len(self.missed) < self.miss):
            self.missed.add(lab["passage_id"])
            key = {"tonic": (key["tonic"] + 1) % 12, "mode": key["mode"]}
        return 0, {"ok": True, "result": {"key": {"key": key, "tied": False, "tied_keys": [key] if key else []},
                                          "outcome": "defined" if key else "undefined"}}


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e52")
    mod = load()
    c.expect(mod.SPLIT == "test" and (mod.PRIMARY_CLASS, mod.PRIMARY_BARS) == ("K1", 8) and mod.BAR_P0 == 0.90 and
             mod.RESAMPLES == 10000 and mod.BOOT_SEED == 20261203 and mod.LIMIT is None and
             set(mod.ESTIMATORS) == {"notes_only", "notes_only_bass1", "notes_only_temperley", "notes_only_as",
                                     "shipped"},
             "E52 frozen settings: test split, K1 at 8 bars, 0.90 bar, 10,000 resamples, seed 20261203, five estimators")
    c.expect(mod.upper_tail(224, 240, 0.90) <= 0.05 < mod.upper_tail(223, 240, 0.90),
             "critical count 224 of 240 at alpha 0.05 (the entry's power note)")
    m240 = mod.mde_binomial(240)
    c.expect(m240 is not None and 0.03 < m240 < 0.06, f"MDE at n = 240: {m240}")
    c.expect(mod.stats.wilson(0, 576)[1] <= mod.FOLLOW_BAR < mod.stats.wilson(0, 24)[1],
             "the 0.10 chord-following bound is attainable at the 576 test cases, not at the 24 dev cases")
    # dev split: 24 contradiction cases, so the bound is raised for the simulation (0 of 24 has upper 0.138)
    mod.SPLIT, mod.PRIMARY_BARS, mod.RESAMPLES, mod.FOLLOW_BAR = "dev", 4, 200, 0.20
    entry = freeze_entry()
    reg = RE.freeze.read_registry(EP.REPO)

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            pp = sim.out_dir / "per-passage.jsonl"
            return res, sim, (pp.read_text(encoding="utf-8").splitlines() if pp.is_file() else [])

    res, sim, lines = run()  # US1-1: a perfect product
    pr = res.get("primary", {})
    c.expect(pr.get("n") == 24 and pr.get("k") == 24 and pr.get("estimate") == 1.0,
             f"US1-1 perfect: 24 of 24 K1 passages at 4 bars: {pr.get('k')}/{pr.get('n')}")
    c.expect(pr.get("interval") == list(mod.stats.wilson(24, 24)), "US1-1 Wilson bounds from the observed counts")
    c.expect(math.isclose(pr.get("p_raw", -1), 0.9 ** 24, rel_tol=1e-12), f"US1-1 raw p = 0.9^24: {pr.get('p_raw')}")
    c.expect(res["outcome"] == "null" and "mde_note" in res["secondary"],
             f"US1-1 n = 24 cannot reach p < 0.05: null, MDE note: {res['outcome']}")
    c.expect(not oracle_runner.load().validate(res, entry, reg), f"result passes the runner's check: {oracle_runner.load().validate(res, entry, reg)}")
    c.expect(len(lines) == 144 + 24, f"per-passage.jsonl: 144 key passages + 24 contradiction cases: {len(lines)}")
    c.expect(res["secondary"]["refused"] == {"notes_only_as": "key.unknown_option"} and
             sum(1 for x in sim.calls if "as" in x) == 1 and
             {"unit": "notes_only_as", "status": "refused: key.unknown_option"} in res["coverage"],
             "US2-2 the as profile is probed once, refused and listed in the coverage")
    sec = res["secondary"]
    c.expect(all(sec["accuracy"]["notes_only"][f"{k}/4"]["rate"] == 1 for k in ("K1", "K2", "K3", "K4", "K5", "K6")),
             "accuracy 1 for every class of a perfect product (K4 tonic-only)")
    c.expect(sec["chord_following"]["shipped"]["k"] == 0 and sec["kappa"]["notes_only_vs_reference"]["n_units"] == 144,
             "chord-following 0, kappa over the 144 key passages")
    c.expect(sec["partial_credit"]["notes_only"]["score"] == 1.0, "partial credit 1 when every estimate is exact")
    c.expect(sec["baseline"]["exact"]["n"] == 144, "baseline scored on every key passage")
    c.expect([s["id"] for s in res["secondaries"]] == ["E52.secondary.mcnemar_contradiction",
                                                        "E52.secondary.mcnemar_clear"], "two McNemar secondaries")

    mod.BAR_P0 = 0.80  # with a lower bar n = 24 reaches p < 0.05: the support path
    res, _, _ = run()
    mod.BAR_P0 = 0.90
    c.expect(res["outcome"] == "support" and res["primary"]["p_raw"] < 0.05, f"support path: {res['outcome']}")

    res, _, _ = run(shipped_follows=True)  # US2-1
    sec, mc = res["secondary"], res["secondaries"][0]
    c.expect(sec["chord_following"]["shipped"]["rate"] == 1 and sec["chord_following"]["notes_only"]["rate"] == 0,
             "US2-1 shipped follows the chord map on every contradiction case, notes_only never")
    c.expect(mc["b"] == 24 and mc["c"] == 0 and mc["p_raw"] < 0.05, f"US2-1 McNemar on contradictions: {mc}")
    c.expect(res["outcome"] == "null", f"a chord-following shipped mode does not move the primary: {res['outcome']}")
    res, _, _ = run(notes_follows=True)  # US2-3
    c.expect(res["outcome"] == "contrary" and "chord map" in res.get("reason", ""),
             f"US2-3 notes_only following the chord map is contrary: {res.get('reason')}")
    res, _, _ = run(miss=12)  # US1-2
    c.expect(res["outcome"] == "contrary" and res["primary"]["k"] == 12 and "accuracy" in res.get("reason", ""),
             f"US1-2 low accuracy is contrary and named: {res['outcome']} {res.get('reason')}")
    res, sim, _ = run(commands=False)  # US1-3
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "US1-3 missing theory key -> not_estimable")
    # FR-002 (T011): the test split is checked against the frozen group hashes. A bounded plan (the first two key
    # items) on a planted root: matching hashes pass, one changed group hash gives not_estimable / fixture_mismatch.
    V, plan = mod.validity, mod.validity.plan_split
    items = [(i, x) for i, x in enumerate(plan("test")) if x[0] == "key"][:2]
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        files, groups = {}, {}
        for index, (kind, params) in items:
            out, group = V.make_item("test", index, kind, params, V.definitions_sha())
            files.update(out)
            groups.setdefault(group, []).extend(sorted(out))
        man = {"test": {"groups": {g: {"sha256": V.set_hash({p: V.sha256(files[p]) for p in ps})}
                                   for g, ps in groups.items()}}}
        (root / V.FIXTURES).mkdir(parents=True)
        mpath = root / V.FIXTURES / "manifest.json"
        mpath.write_text(json.dumps(man), encoding="utf-8")
        ctx = type("Ctx", (), {"root": root})()
        split0 = mod.SPLIT
        try:
            mod.SPLIT = "test"
            by_index = dict(items)  # keep each item at its real index (make_item seeds from it); others are skipped
            V.plan_split = lambda split: [by_index.get(i, ("other", None)) for i in range(max(by_index) + 1)]
            _, bad = mod.materialise(ctx)
            c.expect(bad == [], f"FR-002 matching frozen hashes: no mismatch: {bad}")
            g = sorted(groups)[0]
            man["test"]["groups"][g]["sha256"] = "0" * 64
            mpath.write_text(json.dumps(man), encoding="utf-8")
            sim = Sim(root)
            sim.root = root
            res = mod.scored_result(sim)
            c.expect(res["outcome"] == "not_estimable" and res["coverage"] == [{"unit": g, "status": "fixture_mismatch"}],
                     f"FR-002 a changed group hash -> not_estimable, fixture_mismatch: {res.get('coverage')}")
        finally:
            mod.SPLIT, V.plan_split = split0, plan

    k = mod.kappa([("a", "a"), ("a", "b"), ("b", "b"), ("b", "b")])
    c.expect(abs(k - 0.5) < 1e-12, f"kappa on a hand-computed 2x2 table (0.5): {k}")
    k3 = mod.kappa([("x", "x"), ("y", "y"), ("z", "z"), ("x", "y")])
    c.expect(abs(k3 - (0.75 - 5 / 16) / (1 - 5 / 16)) < 1e-12, f"kappa over three categories: {k3}")
    c.expect(mod.relation((7, "major"), (0, "major")) == "fifth" and mod.relation((9, "minor"), (0, "major")) ==
             "relative" and mod.relation((0, "minor"), (0, "major")) == "parallel", "partial-credit relations")
    c.expect(mod.correct((0, "major"), [(0, "major"), (9, "minor")], [{"tonic_pc": 9, "mode": "minor"}]) and
             mod.correct(None, [], []) and not mod.correct((0, "major"), [], []), "section 12 ties and null")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing",
                          "concurrent"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and EP.exe(a.dev_bin, "midigenesis_ws").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # T008: the bounded dry run of the registered entry (dev split, two passages per class and case).
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in [('SPLIT = "test"', 'SPLIT = "dev"'), ("LIMIT = None", "LIMIT = 2"),
                     ('PRIMARY_CLASS, PRIMARY_BARS = "K1", 8', 'PRIMARY_CLASS, PRIMARY_BARS = "K1", 4'),
                     ("RESAMPLES, BOOT_SEED = 10000, 20261203", "RESAMPLES, BOOT_SEED = 200, 20261203"),
                     ("FOLLOW_BAR = 0.10 ", "FOLLOW_BAR = 0.90 ")]:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e52/analysis.py": text, "tests/r6/theory/fixtures/manifest.json": None}
    for p in (EP.REPO / DEV).iterdir():
        if p.name.startswith(("key-", "contra-")):
            files[f"{DEV}/{p.name}"] = None
    with EP.EntryRoot("E52", files, recorded=True) as p:  # E52 was frozen before the MG-708 margin rule
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res is not None and res.get("outcome") == "not_run" and "method_not_validated" in
                 str(res.get("reason")), f"method gate: no validated methods -> not_run: {res and res.get('reason')}")
        # MG-721's registry (main): cluster_bootstrap_ci is validated from 12 clusters; E52's seed clusters are the 10
        # variants (and this bounded run has fewer), so the runner withholds the result: a finding for the run of record.
        real = EP.REPO / "scripts" / "experiments" / "validated_methods.json"
        if real.is_file():
            p.write("scripts/experiments/validated_methods.json", real.read_bytes())
            r, res = p.run(dev_bin=a.dev_bin)
            c.expect(res is not None and res.get("outcome") == "not_run" and "below 12 clusters" in
                     str(res.get("reason")), f"MG-721 registry: 10 seed clusters are below the validated minimum 12: "
                     f"{res and res.get('reason')}")
        validated = {"schema": "midigenesis.r6.validated_methods.v1", "methods": {
            m: {"status": "validated", "evidence": "planted (test only)"} for m in entry.methods}}
        validated["methods"]["cluster_bootstrap_ci"]["min_clusters"] = 1  # planted (test only): the bounded run has few clusters
        p.write("scripts/experiments/validated_methods.json", json.dumps(validated).encode("utf-8"))
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary", "not_estimable"),
                 f"bounded dry run: a valid result: {res and res.get('outcome')} {r.stdout[-400:]} {r.stderr[-400:]}")
        print(f"dry run (not of record): outcome {res and res.get('outcome')}: {res and res.get('reason')}")
        calls = [x["args"][:2] for x in p.attempts() if x.get("kind") == "call"]
        c.expect(calls.count(["theory", "key"]) >= 20, f"bounded dry run: passages estimated: {len(calls)} calls")
        if res and res.get("primary"):
            print(f"dry run primary: {res['primary']['k']}/{res['primary']['n']}, refused "
                  f"{res.get('secondary', {}).get('refused')}")
    return c.done()


def freeze_entry():
    entries, _ = RE.freeze.load(EP.REPO)
    return entries["E52"]


if __name__ == "__main__":
    sys.exit(main())
