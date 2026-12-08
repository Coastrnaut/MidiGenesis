"""research.r6_e44 (MG-801, R6-149): E44 effective number of metrics. The analyze() path runs on a simulated studio
CLI whose `validity matrix` replies have planted columns (independent noise, copies, a column unknown on 30% of
songs, a constant) and on a synthetic recorded corpus read through the R6-220 loader; the bootstrap's fast ratio is
checked equal to the MG-718 toolkit; the registered entry then runs through the repository's runner on a planted root
with the slot's binaries, bounded to a few songs, seeds and resamples (a dry run, never of record). MG-897: the design
is 24 songs x 5 seeds x 4 engine families = 480 rows in 24 song clusters; the real dry run plants development songs
(tests/fixtures/album) under the R6-004 file names, so no metric matrix is ever computed on an R6-004 realisation
before the run of record. Offline only."""
import ast
import hashlib
import importlib.util
import json
import os
import math
import random
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-939 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m3/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e44" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
import freeze  # noqa: E402
import stats  # noqa: E402

INDEPENDENT = ("ind.a", "ind.b", "ind.c", "ind.d", "ind.e")
COPIES = ("copy.x", "copy.y", "copy.z")
COLUMNS = INDEPENDENT + COPIES + ("gap.u", "flat.c")


def load():
    spec = importlib.util.spec_from_file_location("e44_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def value(stem, seed, col, family=None):
    return random.Random(f"{stem}|{seed}|{family}|{col}").random()


def reply(stem, seed, columns, family=None):
    vals = []
    for c in columns:
        if c.startswith("copy."):
            vals.append(value(stem, seed, "copy", family))
        elif c == "gap.u":
            vals.append(None if int(stem[-2:]) % 3 == 0 else value(stem, seed, c, family))   # 8 of the 24 songs
        elif c == "flat.c":
            vals.append(0.5)
        else:
            vals.append(value(stem, seed, c, family))
    out = {"schema": "x", "song_id": stem, "outcome": "pass", "skipped": [], "unknown": vals.count(None),
           "columns": list(columns), "pieces": [{"piece": "head", "piece_sha256": hashlib.sha256(
               f"{stem}|{seed}|{family}".encode()).hexdigest(), "values": vals}],
           "manifest": {"metric_registry_size": 124, "seed": str(seed)}}
    if family:  # MG-897: 5 engine cells and 1 authored cell; one cell keeps its engine outside declared
        sub = 0 if family == "declared" else 4
        out["engine_family"] = {"name": family, "engine_cells": 5, "substituted": sub,
                                "kept_declared": 0 if family == "declared" else 1, "fallback": 0, "authored_cells": 1,
                                "own_engine": 5 if family == "declared" else 4, "fallbacks": [],
                                "notes_sha256": hashlib.sha256(f"notes|{stem}|{seed}|{family}".encode()).hexdigest()}
        if family == COLLAPSE:  # chore C19: every family cell refused, so the song sounds like the primary family
            out["engine_family"].update(own_engine=0, fallback=4, fallbacks=[
                {"track": "BASS", "section": f"S{i}", "refusing_engine": "af_ground_bass", "fallback_engine": "x",
                 "diagnostic": "form.infeasible", "family_pick": True} for i in range(4)],
                notes_sha256=hashlib.sha256(f"notes|{stem}|{seed}|primary".encode()).hexdigest())
            out["pieces"][0]["values"] = reply(stem, seed, columns, "primary")["pieces"][0]["values"]
    return out


COLLAPSE = None  # chore C19: the family planted as collapsed to fallback (None = none)


PLAN = "MGL 1\nTEMPO 90\nSECTION A 2 BARS { TYPE verse }\n"


def recorded_corpus(n=5):
    """n accepted plans (distinct text per plan) in one local source, plus one failed cell."""
    def jl(rows):
        return "".join(json.dumps(r, sort_keys=True) + "\n" for r in rows)
    src, files, cells = "ev/MG-286/fx-local", {}, []
    base = {"requests": 1, "repairs": 0, "midi_sha256": "ab" * 32, "stop_reasons": ["end_turn"],
            "model": "local-fixture-model"}
    for i in range(n):
        text = PLAN + f"# plan {i}\n"
        files[f"{src}/mgl/local-llm-tools_P{i + 1:03d}_2026.mgl"] = text
        cells.append(dict(base, arm="local-llm-tools", prompt=f"P{i + 1:03d}", seed=2026, status="ok",
                          mgl_sha256=hashlib.sha256(text.encode()).hexdigest()))
    cells.append(dict(base, arm="local-llm-tools", prompt="P099", seed=2026, status="failed", mgl_sha256=None))
    files[f"{src}/cells.jsonl"] = jl(cells)
    files["scripts/experiments/corpus_sources.json"] = json.dumps({"schema": "midigenesis.r6.corpus_sources.v1",
                                                                   "sources": [{"id": "fx-local", "kind": "mg286_run",
                                                                                "path": src, "provider": "local",
                                                                                "date": "2026-12-02"}]})
    return files


class Sim:
    def __init__(self, tmp, songs=24, columns=COLUMNS, crash=(), catalog=True, corpus_files=None):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root = tmp / "root"
        self.bin_dirs, self.fallback_active = {"release": tmp}, False
        d = self.root / "tests/fixtures/r6/main/songs"
        d.mkdir(parents=True)
        for i in range(songs):
            (d / f"main-{i + 1:02d}.mgl").write_text("MGL 1\n", encoding="utf-8")
        files = corpus_files or {"scripts/experiments/corpus_sources.json": json.dumps(
            {"schema": "midigenesis.r6.corpus_sources.v1", "sources": [
                {"id": "absent", "kind": "mg286_run", "path": "ev/MG-286/absent", "provider": "claude"}]})}
        for rel, text in files.items():
            (self.root / rel).parent.mkdir(parents=True, exist_ok=True)
            (self.root / rel).write_bytes(text.encode("utf-8"))
        self.columns, self.crash, self.catalog = columns, set(crash), catalog
        self.calls, self.excluded, self.checks = [], [], []

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def short(self, value):
        return Path(value).name

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws" and request is None
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": "validity matrix"}] if self.catalog else []}}
        assert args[:3] == ["validity", "matrix", "--input"] and Path(args[3]).is_file(), args
        stem, seed = Path(args[3]).stem, int(args[args.index("--seed") + 1])
        family = args[args.index("--engine-family") + 1] if "--engine-family" in args else None
        if (stem, seed) in self.crash or (stem, None) in self.crash:
            return 3221225477, None
        return 0, {"ok": True, "result": reply(stem, seed, self.columns, family)}


def fast_equals_toolkit(c, mod):
    rng = random.Random(7)
    names = [f"m{i}" for i in range(9)]
    rows = []
    for i in range(30):
        r = {m: rng.random() for m in names}
        r["m1"] = round(r["m1"], 1)                      # ties
        r["m2"] = None if i % 7 == 0 else r["m2"]        # unknown on 5 of 30 (kept)
        r["m3"] = None if i % 3 == 0 else r["m3"]        # unknown on 10 of 30 (excluded)
        r["m4"] = 2.0                                    # constant (excluded)
        r["m5"] = None if i % 5 == 0 else r["m0"]        # an incomplete copy
        r["m6"] = None if i % 6 == 1 else r["m6"]        # a second incomplete column
        rows.append(r)
    rows += rows[:6]                                     # duplicated rows, as in a bootstrap draw
    for case, rs in (("planted", rows), ("complete", [{m: r[m] for m in ("m0", "m7", "m8")} for r in rows])):
        ms = sorted({m for r in rs for m in r})
        mat = stats.correlation_matrix(mod.table_of(rs, ms))
        tk = stats.effective_number(mat["metrics"], mat["rho"])["participation_ratio"]
        c.expect(abs(mod.fast_ratio(rs, ms) - tk) <= 1e-9,
                 f"fast ratio equals the toolkit ({case}): {mod.fast_ratio(rs, ms)} vs {tk}")


FIXTURES = Path(__file__).parent / "fixtures"


def real_fixture_census(c, mod):
    """Chore C19, research condition 9: `studio validity matrix --engine-family F` captured from real output on the
    development song 01_ignition (seed 20261203); every key the census reads must be there, and the census on these
    four replies shows 5 of 33 contrast cells collapsed to fallback, with the refusing engines and diagnostics."""
    envs = {f: json.loads((FIXTURES / f"validity-matrix-01_ignition-{f}.json").read_text(encoding="utf-8"))
            for f in mod.FAMILIES}
    for f, env in envs.items():
        fam = env["result"].get("engine_family") or {}
        missing = [k for k in mod.FAMILY_COUNTS + ("fallbacks", "notes_sha256", "name") if k not in fam]
        c.expect(not missing and all(k in env["result"] for k in ("columns", "pieces")) and
                 all(set(fb) >= {"refusing_engine", "diagnostic", "fallback_engine", "track", "section"}
                     for fb in fam.get("fallbacks", [])),
                 f"condition 9: real validity matrix ({f}) carries every key the census reads: missing {missing}")

    class Ctx:
        def studio(self, config, program, args, request=None, timeout=300):
            return 0, envs[args[args.index("--engine-family") + 1]]

        def exclude(self, *a):
            raise AssertionError(a)
    rows = [mod.realise(Ctx(), "01_ignition.mgl", 20261203, "main-01", f) for f in mod.FAMILIES]
    cen = mod.census(rows)
    con = cen["per_family"]["contrast"]
    c.expect(rows[3]["counts"]["engine_cells"] == 33 and con["fallback_cells"] == 5 and con["own_engine"] == 28 and
             con["per_song"]["main-01"]["refusals"] == {"af_ground_bass [form.infeasible]": 2,
                                                        "at_broken_contrary [accompaniment.infeasible]": 3} and
             cen["per_family"]["declared"]["own_engine"] == 33 and cen["collapsed"] == [] and cen["distinct"] == 4,
             f"chore C19 acceptance: 01_ignition contrast has 5 of 33 fallback cells with refusing engine and diagnostic: "
             f"{con['fallback_cells']} {con['per_song']}")


def strict_census(c, mod, run):
    """Chore C29 items 1-2: a cell without own_engine, fallbacks or notes_sha256 is a runner failure (the analysis
    raises, so run_experiment records not_run); a family with no own-engine cell is "collapsed to fallback" only when
    its fallback rows account for its picks, otherwise "kept declared (no own-engine pick)"."""
    global COLLAPSE
    orig = globals()["reply"]
    for key in ("notes_sha256", "own_engine", "fallbacks"):
        def drop(stem, seed, columns, family=None, key=key):
            out = orig(stem, seed, columns, family)
            if family == "alternate" and stem == "main-03" and seed == 20261205:
                del out["engine_family"][key]
            return out
        globals()["reply"] = drop
        try:
            run()
            raised = None
        except KeyError as ex:
            raised = str(ex)
        finally:
            globals()["reply"] = orig
        c.expect(raised is not None and key in raised and "main-03|20261205|alternate" in raised,
                 f"chore C29: a planted cell without {key} is a runner failure: {raised}")

    def kept(stem, seed, columns, family=None):  # no own-engine pick, nothing fell back: the cells stayed declared
        out = orig(stem, seed, columns, family)
        if family == "alternate":
            out["engine_family"].update(own_engine=0, substituted=0, kept_declared=5, fallback=0, fallbacks=[])
        return out
    globals()["reply"] = kept
    try:
        res = run()[0]
    finally:
        globals()["reply"] = orig
    cen = res["secondary"]["families"]["census"]
    c.expect(cen["per_family"]["alternate"]["status"] == mod.KEPT == "kept declared (no own-engine pick)" and
             cen["collapsed"] == [] and cen["kept_declared"] == ["alternate"],
             f"chore C29: no own-engine pick without fallback rows -> 'kept declared (no own-engine pick)': "
             f"{cen['per_family']['alternate']['status']} {cen['collapsed']}")
    COLLAPSE = "contrast"
    try:
        res = run()[0]
    finally:
        COLLAPSE = None
    cen = res["secondary"]["families"]["census"]
    c.expect(cen["per_family"]["contrast"]["status"] == mod.COLLAPSED and cen["collapsed"] == ["contrast"] and
             cen["kept_declared"] == [], f"chore C29: fallback rows account for the picks -> 'collapsed to fallback': "
             f"{cen['per_family']['contrast']['status']}")


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    bounds = [("SEEDS = (20261203, 20261204, 20261205, 20261206, 20261207)", "SEEDS = (20261203, 20261204)"),
              ("RESAMPLES = stats.BOOTSTRAP_RESAMPLES", "RESAMPLES = 20"), ("NULL_SHUFFLES = 1000", "NULL_SHUFFLES = 5")]
    for old, new in bounds:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e44/analysis.py": text, "scripts/experiments/corpus.py": None,
             "scripts/experiments/corpus_sources.json": None, "scripts/experiments/validated_methods.json": None}
    dev = ("01_ignition", "02_long_watch", "03_squall_line")  # MG-897 no-peek: development songs, never R6-004 ones
    for n, stem in enumerate(dev, 1):
        files[f"tests/fixtures/r6/main/songs/main-{n:02d}.mgl"] = (EP.REPO / "tests/fixtures/album" / f"{stem}.mgl").read_bytes()
    with EP.EntryRoot("E44", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        good = res is not None and res.get("outcome") == "support"
        c.expect(good, f"dry run: the real E44 entry completes: {res and res.get('outcome')} {res and res.get('reason')} "
                       f"{r.stdout[-400:]} {r.stderr[-600:]}")
        if not good:
            return
        pr, sec = res["primary"], res["secondary"]
        c.expect(pr["n_realisations"] == 24 and pr["n_songs"] == 3 and pr["n_metrics"] > 20 and
                 pr["n_registry"] and pr["n_columns"] <= pr["n_registry"],
                 f"dry run: 3 songs x 2 seeds x 4 families, metrics kept and registry size: {pr}")
        fam = sec["families"]
        per = fam["per_family"]
        summary = {f: (v["observed"], v["distinct_realisations"], v["substituted"], v["kept_declared"], v["fallback"])
                   for f, v in per.items()}
        c.expect(fam["expected_rows"] == fam["planned_rows"] == fam["observed_rows"] == 24 and fam["clusters"] == 3 and
                 all(per[f]["observed"] == 6 and per[f]["distinct_realisations"] == 6 for f in fam["families"]) and
                 per["declared"]["substituted"] == 0 and
                 all(per[f]["substituted"] > 0 for f in ("primary", "alternate", "contrast")),
                 f"dry run (MG-897): four families, 6 distinct realisations each, declared untouched: {summary}")
        cen = fam["census"]
        c.expect(cen["per_family"]["contrast"]["per_song"]["main-01"]["fallback_cells"] == 10 and
                 cen["hashed"] == 24 and cen["distinct"] <= 24 and
                 sec["dedup_sensitivity"]["label"].startswith("exploratory"),
                 f"dry run (chore C19): census on the real binary, 01_ignition contrast 5 fallback cells per seed: "
                 f"{cen['per_family']['contrast']['per_song'].get('main-01')}")
        c.expect(1.0 <= pr["estimate"] <= pr["n_metrics"] and sec["control"]["holds"] and
                 abs(sec["fast_minus_toolkit"]) <= 1e-9, f"dry run: ratio in range, control holds: {sec['control']}")
        c.expect(sec["recorded_plans"]["status"] == "not_estimable" and sec["recorded_plans"].get("missing_sources"),
                 "dry run: recorded sources absent -> stratum not_estimable with the sources, primary unaffected")
        for name in ("realisations.json", "matrix.json"):
            c.expect((p.out / name).is_file(), f"dry run: {name} written")
        progs = {x.get("program") for x in p.attempts() if x.get("kind") == "call"}
        c.expect(progs == {"midigenesis_ws"}, f"only the release studio host is called: {progs}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e44")
    mod = load()
    reg = json.loads((EP.REPO / "scripts/experiments/multiplicity_registry.json").read_text(encoding="utf-8"))
    entry = freeze.load(EP.REPO)[0]["E44"]
    c.expect(mod.FAMILIES == ("declared", "primary", "alternate", "contrast"),
             "MG-897: the four engine families of the contract, in contract order")
    c.expect(mod.SEEDS == (20261203, 20261204, 20261205, 20261206, 20261207) and mod.SEED == 20261203 and
             mod.RESAMPLES == 10000 and mod.NULL_SHUFFLES == 1000 and not entry.confirmatory,
             "E44 settings: five run seeds, bootstrap 10,000 at seed 20261203, 1,000 shuffles; a census")
    c.expect(len(list((EP.REPO / mod.SONGS).glob("*.mgl"))) == 24, "the 24 R6-004 songs")
    fast_equals_toolkit(c, mod)

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            return res, sim, outs, oracle_runner.load().validate(res, entry, reg)

    res, sim, outs, probs = run(columns=INDEPENDENT)  # US1-1 at the full 10,000 resamples
    pr = res["primary"]
    c.expect(res["outcome"] == "support" and abs(pr["estimate"] - 5) <= 1.25 and
             3.0 <= pr["interval"][0] <= pr["interval"][1] <= 5.0 + 1e-9 and pr["resamples"] == 10000 and
             pr["n_realisations"] == 480 and pr["n_songs"] == 24 and probs == [],
             f"US1-1 five independent columns: ratio near 5 with an interval, support: {pr} {probs}")
    c.expect(len(sim.calls) == 1 + 480, f"one call per song, seed and family: {len(sim.calls)}")
    fam = res["secondary"]["families"]
    per = fam["per_family"]
    c.expect(fam["expected_rows"] == fam["planned_rows"] == fam["observed_rows"] == 480 and fam["clusters"] == 24 and
             all(per[f]["observed"] == 120 and per[f]["distinct_realisations"] == 120 and len(per[f]["per_song"]) == 24
                 for f in mod.FAMILIES) and per["declared"]["substituted"] == 0 and per["contrast"]["kept_declared"] == 120
             and per["primary"]["authored_cells"] == 120,
             f"MG-897: 480 rows in 24 clusters, distinct realisations and cell counts per family: {fam['expected_rows']}")
    fam_calls = [x[x.index("--engine-family") + 1] for x in sim.calls if "--engine-family" in x]
    c.expect(sorted(set(fam_calls)) == sorted(mod.FAMILIES) and all(fam_calls.count(f) == 120 for f in mod.FAMILIES),
             "MG-897: every song and seed realised once per family")
    mod.RESAMPLES, mod.NULL_SHUFFLES = 300, 40

    res, sim, outs, probs = run()  # US1-2, US1-4, US2
    pr, sec = res["primary"], res["secondary"]
    c.expect(res["outcome"] == "support" and pr["n_metrics"] == 8 and pr["n_columns"] == 10 and
             pr["n_registry"] == 124 and probs == [], f"US1 planted table: 8 metrics kept of 10 columns: {pr} {probs}")
    c.expect(sec["clusters"] == [list(COPIES)] and sec["partners"]["copy.x"] == ["copy.y", "copy.z"] and
             4.2 <= pr["estimate"] <= 5.0, f"US1-2 copies form one cluster, ratio near 64/14: {sec['clusters']} {pr['estimate']}")
    ex = {e["metric"]: e for e in sec["excluded"]}
    c.expect(set(ex) == {"gap.u", "flat.c"} and ex["gap.u"]["unknown_share"] > 0.2 and ex["flat.c"]["reason"] ==
             "constant", f"US1-4 unknown and constant metrics excluded and listed: {sec['excluded']}")
    c.expect(sec["control"]["holds"] and sec["control"]["metric"] == "copy.x" and sec["control"]["rho"] == 1.0,
             f"duplicated-metric control holds: {sec['control']}")
    eig = sec["eigenvalues"]
    c.expect(len(eig) == 8 and abs(sum(eig) - 8) <= 1e-9 and 1 <= sec["components_80"] <= sec["components_90"] <= 8
             and sec["kaiser"] >= 1 and abs(sec["fast_minus_toolkit"]) <= 1e-9,
             f"US2 eigenvalue profile, components at 80/90%, Kaiser: {sec['components_80']} {sec['components_90']}")
    nl = sec["null"]
    c.expect(nl["shuffles"] == 40 and nl["defined"] == 40 and nl["p2_5"] <= nl["median"] <= nl["p97_5"] and
             nl["median"] > pr["estimate"], f"US2 column-shuffle null above the planted structure: {nl}")
    st = sec["stability"]
    c.expect([s["seed"] for s in st] == list(mod.SEEDS) and all(s["n"] == 96 and 0 <= s["rand_index"] <= 1 for s in st)
             and all(s["clusters"] >= 1 for s in st), f"US2 per-seed stability with Rand index: {st}")
    c.expect(len(outs["realisations.json"]) == 480 and outs["matrix.json"]["metrics"] == sorted(INDEPENDENT + COPIES),
             "realisations.json and matrix.json written")
    rp = sec["recorded_plans"]
    c.expect(rp["status"] == "not_estimable" and rp["missing_sources"] == ["ev/MG-286/absent"],
             f"US3 missing corpus source: stratum not_estimable with the source; primary support: {rp}")

    res, sim, _, probs = run(corpus_files=recorded_corpus())  # US3
    rp = res["secondary"]["recorded_plans"]
    c.expect(res["outcome"] == "support" and rp["status"] == "observed" and rp["n_plans"] == 5 and
             len(rp["plans"]) == 5 and all(p["provider"] == "local" for p in rp["plans"]) and
             res["primary"]["n_realisations"] == 480 and probs == [],
             f"US3 recorded plans: own block, 5 plans, never pooled: {rp.get('status')} {rp.get('reason')}")
    plan_calls = [x for x in sim.calls if len(x) > 3 and Path(x[3]).parent.name == "mgl"]
    c.expect(len(plan_calls) == 5 and all(x[x.index("--seed") + 1] == "20261203" for x in plan_calls),
             f"US3 each accepted plan realised once at seed 20261203: {len(plan_calls)}")

    cen, dd = res["secondary"]["families"]["census"], res["secondary"]["dedup_sensitivity"]
    c.expect(cen["distinct"] == 480 and cen["collapsed"] == [] and cen["duplicate_groups"] == [] and
             cen["per_family"]["contrast"]["own_engine"] == 480 and dd["removed"] == 0 and
             abs(dd["estimate"] - res["primary"]["estimate"]) <= 1e-12 and "exploratory" in dd["label"] and
             res["primary"]["n_distinct"] == 480,
             f"chore C19: no duplicates -> 480 distinct, nothing collapsed, dedup equals the primary: {dd}")
    global COLLAPSE
    COLLAPSE = "contrast"
    try:
        res, _, _, probs = run()
    finally:
        COLLAPSE = None
    cen, dd = res["secondary"]["families"]["census"], res["secondary"]["dedup_sensitivity"]
    pc = cen["per_family"]["contrast"]
    c.expect(res["outcome"] == "support" and res["primary"]["n_realisations"] == 480 and probs == [] and
             cen["collapsed"] == ["contrast"] and pc["status"] == "collapsed to fallback" and
             pc["duplicate_realisations"] == 120 and cen["per_family"]["primary"]["duplicate_realisations"] == 120 and
             cen["distinct"] == 360 and len(cen["duplicate_groups"]) == 120 and pc["fallback_cells"] == 480 and
             pc["per_song"]["main-01"]["refusals"] == {"af_ground_bass [form.infeasible]": 20} and
             len(pc["no_contrast_songs"]) == 24 and dd["removed"] == 120 and dd["n_realisations"] == 360 and
             dd["resamples"] == mod.RESAMPLES and dd["seed"] == 20261203,
             f"chore C19: a planted collapsed family: duplicates, 'collapsed to fallback', 360 of 480 distinct, kept in "
             f"the primary, dedup sensitivity on 360: {cen['collapsed']} {cen['distinct']} {dd.get('removed')}")
    real_fixture_census(c, mod)
    strict_census(c, mod, run)

    orig = mod.control_column
    mod.control_column = lambda v: {k: v.get((k + 1) % len(v)) for k in v}  # US1-3: a broken control path
    res, _, _, probs = run()
    mod.control_column = orig
    c.expect(res["outcome"] == "not_estimable" and "void" in res["reason"] and not res["secondary"]["control"]["holds"]
             and probs == [], f"US1-3 the control does not cluster: void: {res.get('reason')}")

    res, sim, _, probs = run(crash={("main-02", 20261204), ("main-05", None)})
    c.expect(res["outcome"] == "support" and res["primary"]["n_realisations"] == 456 and
             res["primary"]["n_songs"] == 23 and len(sim.excluded) == 24 and probs == [] and
             res["secondary"]["families"]["observed_rows"] == 456 and res["secondary"]["families"]["planned_rows"] == 480,
             f"excluded calls are counted and listed, never resent: {len(sim.excluded)} {res['primary']['n_songs']}")
    res, sim, _, probs = run(crash={(f"main-{i:02d}", None) for i in range(1, 25)})
    c.expect(res["outcome"] == "not_estimable" and len(sim.excluded) == 480 and probs == [],
             f"every call excluded: not_estimable: {res.get('reason')}")
    res, _, _, probs = run(catalog=False)
    c.expect(res["outcome"] == "not_estimable" and probs == [], "missing command")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(x for x in names if x)}")
    c.expect(len(mod.DEVIATIONS) == 5 and not math.isnan(mod.fast_ratio([{"a": 1, "b": 2}, {"a": 2, "b": 1}],
                                                                         ["a", "b"])),
             "DEVIATIONS lists the five method notes")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
