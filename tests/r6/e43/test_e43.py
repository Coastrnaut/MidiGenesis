"""research.r6_e43 (MG-800, R6-148): the E43 known-groups and graded-sensitivity analysis. The analyze() path runs on a
simulated studio CLI answering `validity levels` with planted per-level metric values over a synthetic stand-in holdout
folder (12 placeholder songs, never the real holdout) and 24 placeholder main-set songs with a planted level-set
manifest; then the real E43 entry runs through the repository's runner on a planted root whose holdout folder is a
synthetic stand-in (two development main-set songs under stand-in names, unsealed in the MG-776 layout), bounded to two
songs, two constructs and one seed, with the slot's binaries (a dry run, never of record). Offline only."""
import ast
import hashlib
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "holdout"))
import entry_plant as EP  # noqa: E402
import standin as SI  # noqa: E402

# MG-935 (B2, the platform plan M2): the pre-migration analysis from the oracle export (tests/evidence/entries/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e43" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import freeze  # noqa: E402
import run_experiment  # noqa: E402
import stats  # noqa: E402

NULL_PERM = (3, 1, 2, 0, 5, 4)  # rho 3/7 against the levels


def load():
    spec = importlib.util.spec_from_file_location("e43_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    mod.RESAMPLES = 200  # faster bootstraps on the simulated runs
    return mod


def piece_sha(stem, construct, level, seed):
    return hashlib.sha256(f"{stem}|{construct}|{level}|{seed}".encode()).hexdigest()


class Sim:
    """A simulated studio CLI. Declared metrics respond to their construct as declared (`mode` respond), against it
    (contrary), or with a permuted level order on songs 7..12 of the holdout (null); `crash` = {(stem, seed)}."""

    def __init__(self, tmp, mod, mode="respond", crash=(), manifest="match"):
        self.root, self.out_dir, self.mod, self.mode, self.crash = tmp, tmp / "out", mod, mode, set(crash)
        self.out_dir.mkdir()
        self.fallback_active, self.calls, self.excluded, self.checks = False, [], [], []
        self.holdout = tmp / "standin-holdout"
        self.holdout.mkdir()
        for n in range(1, 13):
            (self.holdout / f"song-{n:02d}.mgl").write_text("MGL 1\n# synthetic stand-in\n", encoding="utf-8")
        main = tmp / mod.MAIN_SONGS
        main.mkdir(parents=True)
        for n in range(1, 25):
            (main / f"main-{n:02d}.mgl").write_text("MGL 1\n", encoding="utf-8")
        entries = []
        for n in range(1, 25):
            for c in mod.CONSTRUCT_MAP:
                outs = "".join(piece_sha(f"main-{n:02d}", c, lvl, s) + "\n" for lvl in mod.LEVELS for s in mod.SEEDS)
                entries.append({"song_id": f"main-{n:02d}", "construct": c, "outputs_sha256": hashlib.sha256(outs.encode()).hexdigest()})
        if manifest == "mismatch":
            entries[5]["outputs_sha256"] = "0" * 64
        raw = json.dumps({"schema": "midigenesis.r6.construct_levels.v1", "entries": entries}).encode()
        (tmp / mod.LEVELS_MANIFEST).parent.mkdir(parents=True)
        (tmp / mod.LEVELS_MANIFEST).write_bytes(raw)
        (tmp / mod.LEVELS_FROZEN).write_text(json.dumps({"manifest_sha256": hashlib.sha256(raw).hexdigest()}), encoding="utf-8")

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def value(self, stem, construct, metric, level):
        declared = dict(self.mod.CONSTRUCT_MAP[construct])
        if metric not in declared:
            return 0.5  # constant: undefined rho (no response, no leakage)
        d = declared[metric]
        if self.mode == "contrary":
            return -d * level
        if self.mode == "null" and stem.startswith("song-") and int(stem[5:]) > 6:
            return d * NULL_PERM[level]
        return d * level

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws" and args[:2] == ["validity", "levels"]
        self.calls.append(list(args))
        stem, seed = Path(args[args.index("--input") + 1]).stem, int(args[args.index("--seed") + 1])
        if (stem, seed) in self.crash:
            return 3221225477, None
        metrics = sorted({m for ms in self.mod.CONSTRUCT_MAP.values() for m, _ in ms}) + ["other.metric"]
        pieces = [{"construct": c, "level": lvl, "status": "ok", "piece_sha256": "x",
                   "label": {"output_sha256": piece_sha(stem, c, lvl, seed), "eligible": 5, "planted": lvl}}
                  for c in self.mod.CONSTRUCT_MAP for lvl in self.mod.LEVELS]
        song = {c: {m: [self.value(stem, c, m, lvl) for lvl in self.mod.LEVELS] for m in metrics}
                for c in self.mod.CONSTRUCT_MAP}
        return 0, {"ok": True, "result": {"levels": list(self.mod.LEVELS), "pieces": pieces, "song": song,
                                          "outcome": "pass", "seed": str(seed)}}


def run(mod, holdout=True, **kw):
    with tempfile.TemporaryDirectory() as td:
        sim = Sim(Path(td), mod, **kw)
        res = mod.analyze(sim, sim.holdout if holdout else None)
        outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
        return res, sim, outs


def simulated(c, mod):
    res, sim, outs = run(mod)  # US1-1
    p = res["primary"]
    want = stats.wilcoxon_signed_rank([0.2] * 12)["p_greater"]
    c.expect(res["outcome"] == "support" and p["n_units"] == 12 and abs(p["p_raw"] - want) < 1e-12 and
             abs(p["estimate"] - 0.2) < 1e-9 and all(abs(v - 0.2) < 1e-9 for v in p["song_values"]) and
             p["method"] == "wilcoxon_signed_rank_exact" and len(p["interval"]) == 2 and p["mde"] > 0,
             f"US1-1 song values 0.2, exact p {want}, shift 0.2: {p.get('p_raw')} {p.get('estimate')} {res.get('reason')}")
    c.expect(len(sim.calls) == 36 * 3, f"one levels call per (song, seed): {len(sim.calls)}")
    c.expect(sorted(outs) == ["levels-manifest-h.json", "metrics.json", "songs.json"], f"evidence files: {sorted(outs)}")
    sec = res["secondary"]
    c.expect(sec["strata"]["M"]["status"] == "ok" and sec["level_set"]["regenerated_matches"] and
             sec["level_set"]["compared"] == 24 * 9, f"US2-1 M level set equals the planted frozen manifest: {sec['level_set']}")
    rows = outs["metrics.json"]
    decl = [r for r in rows if not r["control"]]
    c.expect(len(decl) == 2 * sum(len(v) for v in mod.CONSTRUCT_MAP.values()) and
             all(r["verdict"] == "holds" and r["auc"]["estimate"] == 1.0 and r["violations"] == 0 and
                 r["bh_p"] is not None for r in decl),
             "US2-1 every declared metric holds in both strata with AUC 1, no isotonic violation and a BH p")
    ctl = [r for r in rows if r["control"]]
    c.expect(len(ctl) == 2 * 9 * 2 and all(r["verdict"] != "holds" for r in ctl), "controls fail in both strata")
    c.expect(sec["agreement"]["pairs"] == len(decl) // 2 and sec["agreement"]["share"] == 1.0, f"US2-3 agreement: {sec['agreement']}")
    c.expect(all(v.startswith("not_estimable") for v in sec["redteam"].values()), "RT-C15-2 and RT-C16-1 not estimable")
    man = outs["levels-manifest-h.json"]
    c.expect(len(man["entries"]) == 12 * 9 and len(sec["h_manifest_sha256"]) == 64, "H level-set manifest written and hashed")

    res, _, _ = run(mod, mode="contrary")  # US1-2
    c.expect(res["outcome"] == "contrary" and res["primary"]["estimate"] < 0, f"US1-2 contrary: {res.get('outcome')}")
    res, _, _ = run(mod, mode="null")
    d = [0.2] * 6 + [3 / 7 - 0.8] * 6
    t = stats.wilcoxon_signed_rank(d)
    c.expect(res["outcome"] == "null" and abs(res["primary"]["p_raw"] - t["p_greater"]) < 1e-12 and t["p_less"] >= 0.05,
             f"US1-2 mixed songs -> null: {res.get('outcome')} {res['primary'].get('song_values')}")

    res, sim, _ = run(mod, holdout=False)  # US1-3: no sealed list at all
    c.expect(res["outcome"] == "not_estimable" and "holdout not verified" in res["reason"] and not sim.calls,
             f"US1-3 no verified holdout -> not_estimable, no studio call: {res.get('reason')}")
    with tempfile.TemporaryDirectory() as td:  # US1-3: a sealed list, nothing unsealed
        sim = Sim(Path(td), mod)
        (sim.root / SI.HASH_FILE).parent.mkdir(parents=True, exist_ok=True)
        (sim.root / SI.HASH_FILE).write_bytes(SI.render_hash_file(SI.standin_files()).encode())
        res = mod.analyze(sim)
        c.expect(res["outcome"] == "not_estimable" and res["reason"].endswith("sealed") and not sim.calls,
                 f"US1-3 sealed holdout -> not_estimable naming the state: {res.get('reason')}")

    saved = mod.control_value  # US1-4
    mod.control_value = lambda name, song, construct, seed, level: float(level)
    try:
        res, _, _ = run(mod)
    finally:
        mod.control_value = saved
    c.expect(res["outcome"] == "not_estimable" and res["reason"].startswith("void: control"), f"US1-4 void: {res.get('reason')}")

    res, _, outs = run(mod, manifest="mismatch")  # US2-2
    sec = res["secondary"]
    c.expect(res["outcome"] == "support" and sec["strata"]["M"]["status"] == "not_estimable: level_set_mismatch" and
             sec["level_set"]["differing"] == 1 and not any(r["stratum"] == "M" for r in outs["metrics.json"]),
             f"US2-2 a differing level-set entry refuses M, the primary unchanged: {sec['level_set']}")

    res, sim, _ = run(mod, crash={("song-03", mod.SEEDS[1])})
    c.expect(res["outcome"] == "support" and res["primary"]["n_units"] == 11 and
             any(u == f"H:song-03:{mod.SEEDS[1]}" for u, _ in sim.excluded), "a crashed song is excluded and listed (n 11)")
    with tempfile.TemporaryDirectory() as td:  # chore C20: a dry run writes no raw table (fails without of_record)
        sim = Sim(Path(td), mod)
        sim.mode = "dry"
        res = mod.analyze(sim, sim.holdout)
        c.expect(res["outcome"] == "support" and not (sim.out_dir / "raw.json").exists() and "raw_tables" not in res,
                 f"chore C20: dry mode writes no raw.json and no raw_tables: {sorted(f.name for f in sim.out_dir.iterdir())}")
    saved = mod.of_record  # C13: the table is written by the run of record only; here on the synthetic stand-in
    mod.of_record = lambda ctx: True
    try:
        EP.raw_table_checks(c, "E43", lambda: (lambda r: (r[0], r[2].get("raw.json")))(
            run(mod, crash={("song-03", mod.SEEDS[1])})), failed=["song-03"])
    finally:
        mod.of_record = saved

    with tempfile.TemporaryDirectory() as td:
        sim = Sim(Path(td), mod)
        sim.fallback_active = True
        res = mod.analyze(sim, sim.holdout)
        c.expect(res["primary"]["method"] == "sign_test" and abs(res["primary"]["p_raw"] - stats.sign_test([0.2] * 12)["p_greater"]) < 1e-12,
                 "fallback: exact sign test")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    bounds = {"CONSTRUCTS = None": 'CONSTRUCTS = ("repetition", "density")', "MAX_SONGS = None": "MAX_SONGS = 2",
              "SEEDS = (20261203, 20261204, 20261205)": "SEEDS = (20261203,)",
              "RESAMPLES = stats.BOOTSTRAP_RESAMPLES": "RESAMPLES = 200"}
    for old, new in bounds.items():
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line {old!r}")
        text = text.replace(old, new)
    main = EP.REPO / "tests/fixtures/r6/main/songs"
    files = {"scripts/experiments/e43/analysis.py": text, "tests/r6/metamorphic/levels/manifest.json": None,
             "tests/r6/metamorphic/levels/frozen.json": None,
             "tests/fixtures/r6/main/songs/main-01.mgl": None, "tests/fixtures/r6/main/songs/main-02.mgl": None,
             run_experiment.VALIDATED_METHODS: None,
             # E43 is recorded in the repository's frozen.json before the MG-708 margin rule; recorded entries are
             # never re-judged, so the planted root records it the same way.
             freeze.FROZEN: json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                        "entries": {"E43": freeze.read_frozen(EP.REPO)["entries"]["E43"]},
                                        "claim_table_rules": {"path": freeze.RULES, "sha256": None}})}
    standin = {f"songs/song-{i:02d}.mgl": (main / f"main-{i + 2:02d}.mgl").read_bytes() for i in (1, 2)}
    marker = max(standin["songs/song-01.mgl"].decode("utf-8").splitlines(), key=len)  # the song's longest line
    with EP.EntryRoot("E43", files) as p:
        SI.plant_unsealed(p.root, standin)
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "null", "contrary")
        c.expect(ok, f"bounded dry run: an outcome on the stand-in holdout: {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        sec = res["secondary"]
        c.expect(res["primary"]["n_units"] == 2 and sec["strata"]["M"]["status"] == "not_estimable: level_set_mismatch",
                 f"bounded dry run: two holdout songs; one seed cannot reproduce the 3-seed frozen M set: {sec['strata']} {sec['level_set']}")
        rows = json.loads((p.out / "metrics.json").read_text(encoding="utf-8"))
        c.expect(any(r["construct"] == "repetition" and not r["control"] for r in rows),
                 "bounded dry run: per-metric rows from the real command")
        texts = "".join((p.out / n).read_text(encoding="utf-8") for n in ("result.json", "songs.json", "metrics.json", "attempts.jsonl"))
        c.expect(marker not in texts and str(p.tmp) not in texts, "FR-009 no holdout content and no absolute path in the evidence")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")
        c.expect(not (p.out / "raw.json").exists() and "raw_tables" not in man,
                 f"chore C20: the dry run writes no raw.json and lists no raw_tables: {sorted(man)}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e43")
    mod = load()
    c.expect(mod.SEEDS == (20261203, 20261204, 20261205) and mod.LEVELS == (0, 1, 2, 3, 4, 5) and mod.THRESHOLD == 0.8
             and len(mod.CONSTRUCT_MAP) == 9 and all(2 <= len(v) <= 4 for v in mod.CONSTRUCT_MAP.values()),
             "E43 sizes: seeds 20261203..05, levels 0..5, threshold 0.8, 9 constructs with 2-4 declared metrics")
    simulated(c, mod)
    if not (a.dev_bin and EP.exe(a.dev_bin, "midigenesis_ws").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
