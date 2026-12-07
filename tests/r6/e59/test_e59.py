"""research.r6_e59 (MG-815, R6-223): the E59 trivial-generator contrast. analyze() runs on a simulated studio CLI (three
songs, two seeds, planted composite and metric values: support, null, contrary, missing composite, a crash, recorded
plans of two providers); the registered entry then runs through the repository's runner on a planted root with the
slot's binaries, bounded to two songs and one seed (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import random
import sys
import tempfile
import types
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import corpus  # noqa: E402  (scripts/experiments, put on the path by entry_plant)
import freeze  # noqa: E402
import smf  # noqa: E402
import stats  # noqa: E402

# MG-934 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e59" / "analysis.py"
CARDS = [{"id": "m.conf", "kind": "conformance"}, {"id": "m.guard", "kind": "guard"}, {"id": "m.desc", "kind": "descriptor"}]


def load():
    spec = importlib.util.spec_from_file_location("e59_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(ANALYSIS.parent))
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI: snapshot (writes a real 8-bar SMF), metrics card --all and analyze --all --input with
    planted values; `composite(set, index)` gives the planted composite (None: not reported)."""

    def __init__(self, tmp, mod, composite, crash=()):
        self.root, self.out_dir, self.mod = tmp, tmp / "out", mod
        self.out_dir.mkdir()
        self.composite, self.crash = composite, set(crash)
        self.calls, self.excluded, self.kept, self.controls_first = [], [], [], None

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def keep_song(self, path, arm, unit, seed, model="", command="", sources=()):
        self.kept.append((arm, unit))

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args[:2] == ["metrics", "card"]:
            return 0, {"ok": True, "result": {"cards": CARDS}}
        if args[0] == "snapshot":
            out = Path(args[args.index("--out") + 1])
            if Path(args[args.index("--input") + 1]).stem in self.crash:
                return 3221225477, None
            self.mod.write_smf(out, 600000, (3, 4), [(t, 60 + t // 480 % 12, 480, 90) for t in range(0, 480 * 24, 480)])
            return 0, {"ok": True, "result": {}}
        assert args[:3] == ["analyze", "--all", "--input"], args
        if self.controls_first is None:
            self.controls_first = (self.out_dir / "controls.json").is_file()
        path = Path(args[3])
        folder, stem = path.parent.name, path.stem
        kind = {"refs": "songs", "recorded": "recorded"}.get(folder, stem.split("-")[0])
        k = sum(1 for c in self.calls if c[0] == "analyze")
        values = {"m.conf": 0.9 + k * 1e-3 if kind in ("songs", "recorded") else (0.99 if kind == "random" else 0.2),
                  "m.guard": 0.7 if kind in ("songs", "recorded") else None, "m.desc": 0.5}
        result = {"report": {"metrics": [{"id": m, "value": v} for m, v in values.items()]}}
        c = self.composite(kind, k)
        if c is not None:
            result["composite"] = {"score": c}
        return 0, {"ok": True, "result": result}


def scenario(name):
    def f(kind, k):
        if name == "missing":
            return None
        song = kind in ("songs", "recorded")
        if name == "null" and kind == "arpeggio":
            return 0.8 + (k % 3) * 0.01
        if name == "contrary" and kind == "chord":
            return 0.95 + k * 1e-4
        return 0.8 + (k % 3) * 0.01 if song else 0.1 + k * 1e-4
    return f


def fake_corpus(missing=()):
    cells = [{"id": f"c{i}", "arm": "claude-direct-mgl" if i < 5 else "local-llm", "provider": "claude" if i < 5 else
              "local", "prompt": f"P{i % 2:03d}", "seed": 7, "plan_file": f"plans/c{i}.mgl", "model": "m",
              "grade": "bindable" if i != 4 else "unbindable", "reason": "mgl_sha256_mismatch" if i == 4 else None,
              "kind": "cell"} for i in range(8)]
    return types.SimpleNamespace(missing_local_sources=lambda root: list(missing), LLM_ARMS=corpus.LLM_ARMS,
                                 sha256_bytes=corpus.sha256_bytes,
                                 load=lambda root: types.SimpleNamespace(iter_records=lambda kind: iter(cells)))


def p_problems(res):
    reg = json.loads((EP.REPO / "scripts/experiments/multiplicity_registry.json").read_text(encoding="utf-8"))
    return freeze.result_p_problems(res, types.SimpleNamespace(id="E59"), reg)


# T006: bounded dry run of the registered entry on a planted root with this build: two songs, one seed, 200 resamples,
# by editing three lines of the planted copy (the frozen analysis and its run of record keep 24 songs, three seeds and
# 10,000 resamples). Never of record.
BOUNDS = [('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONGS = ["main-01", "main-02"]'),
          ("SEEDS = (20261203, 20261204, 20261205)", "SEEDS = (20261203,)"),
          ("RESAMPLES = 10000", "RESAMPLES = 200")]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    # E59 was frozen before the MG-708 margin rule and is never re-judged: the planted frozen.json holds its recorded
    # hash, so the planted freeze only records the rules and regenerates the multiplicity registry.
    frozen = {"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
              "entries": {"E59": json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(
                  encoding="utf-8"))["entries"]["E59"]}, "claim_table_rules": {"path": freeze.RULES, "sha256": None}}
    files = {"scripts/experiments/e59/analysis.py": text, "scripts/experiments/validated_methods.json": None,
             "scripts/experiments/frozen.json": json.dumps(frozen, indent=2)}
    for s in ("main-01", "main-02"):
        files[f"tests/fixtures/r6/main/songs/{s}.mgl"] = None
    with EP.EntryRoot("E59", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        c.expect(res is not None and res.get("outcome") == "not_estimable" and "no composite" in res.get("reason", ""),
                 f"bounded dry run: not_estimable without a composite in studio analyze: {res and res.get('outcome')} "
                 f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        print(f"dry run (not of record): outcome {res and res.get('outcome')}: {res and res.get('reason')}")
        calls = [x["args"] for x in p.attempts() if x.get("kind") == "call"]
        an = [a for a in calls if a[:2] == ["analyze", "--all"]]
        c.expect(sum(a[0] == "snapshot" for a in calls) == 2 and len(an) == 8 and
                 all(a[2] == "--input" and a[3].endswith(".mid") for a in an),
                 f"bounded dry run: 2 songs + 6 controls, every one scored from SMF through --input: {calls}")
        pm = p.out / "per-metric.json"
        per = json.loads(pm.read_text(encoding="utf-8")) if pm.is_file() else {}
        songs = [x for x in per.get("rows", []) if x["reference_set"] == "songs" and x["auc"] is not None]
        c.expect(len(songs) > 30 and per.get("recorded", {}).get("status") == "not_estimable",
                 f"bounded dry run: per-metric rows from the real registry ({len(songs)}); recorded sets not_estimable")
        cj = p.out / "controls.json"
        c.expect(cj.is_file() and len(json.loads(cj.read_text(encoding="utf-8"))["controls"]) == 6,
                 "bounded dry run: six controls listed with sha256")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e59")
    mod = load()
    c.expect(len(mod.SONGS) == 24 and mod.SEEDS == (20261203, 20261204, 20261205) and mod.RESAMPLES == 10000 and
             mod.NULL_AUC == 0.75 and mod.GENERATORS == ("chord", "arpeggio", "random"), "E59 sizes, seeds, resamples")
    rng = random.Random(5)
    for _ in range(50):
        x, y = [rng.randint(0, 5) for _ in range(rng.randint(1, 9))], [rng.randint(0, 5) for _ in range(rng.randint(1, 9))]
        if abs(mod.rank_auc(x, y) - stats.auc_mann_whitney(x, y)) > 1e-12:
            c.expect(False, f"rank AUC equals stats.auc_mann_whitney on {x} {y}")
            break
    ruling = ["harmony.chord_tone_ratio", "melody.stepwise_ratio", "melody.leap_recovery", "melody.motif_recurrence",
              "melody.interval_entropy", "melody.phrase_development", "rhythm.accent_alignment", "interval.gap_fill",
              "longform.energy_arc_fit", "tension.curve_correlation"]
    c.expect(mod.HEADLINE == ruling and mod.PLANNED_PROMPTS == 30,
             "headline list fixed by the research ruling of 2026-12-06 (composite plus 10 manuscript metrics)")
    mod.SONGS, mod.SEEDS, mod.RESAMPLES = ["main-01", "main-02", "main-03"], (20261203, 20261204), 300
    mod.HEADLINE = ["m.conf", "m.guard", "absent.metric"]  # the simulated registry's metrics
    real_corpus = mod.corpus

    def run(name, crash=(), corp=None):
        mod.corpus = corp or real_corpus
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), mod, scenario(name), crash)
            res = mod.analyze(sim)
            pm = sim.out_dir / "per-metric.json"
            per = json.loads(pm.read_text(encoding="utf-8")) if pm.is_file() else None
            cj = json.loads((sim.out_dir / "controls.json").read_text(encoding="utf-8"))
            ctrl = sim.out_dir / "controls" / "arpeggio-main-01-s20261203.mid"
            song = smf.read(ctrl.read_bytes()) if ctrl.is_file() else None
            return res, sim, per, cj, song

    res, sim, per, cj, song = run("support")
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("p_raw") == 0.0 and pr.get("mde") == 0.90 and
             all(v["auc"] == 1.0 for v in pr.get("by_generator", {}).values()),
             f"US1-1 support: every song above every control: {res.get('outcome')} {res.get('reason')}")
    c.expect(not p_problems(res), f"one registered primary p, secondary p with ids, no adjusted key: {p_problems(res)}")
    c.expect(sim.controls_first is True and len(cj["controls"]) == 18 and all(len(x["sha256"]) == 64
                                                                               for x in cj["controls"]),
             "controls.json (18 controls with sha256) written before the first score")
    c.expect(len(sim.kept) == 18, "every control kept as a song")
    c.expect(song is not None and smf.tempo_map(song)[0][1] == 600000 and smf.metre_map(song)[0][1:] == (3, 4) and
             max(on + d for _, on, _, d, _, _ in smf.notes(song)) == 24 * 480,
             "a control has the reference's tempo, metre and length (24 quarters = 8 bars of 3/4)")
    an = [x for x in sim.calls if x[0] == "analyze"]
    c.expect(len(an) == 3 + 18 and all(x[3].endswith(".mid") for x in an), "every arm scored from SMF through --input")
    rows = {(r["metric"], r["generator"]): r for r in per["rows"] if r["reference_set"] == "songs"}
    c.expect(rows[("m.conf", "random")].get("above_median") and not rows[("m.conf", "chord")].get("above_median"),
             "US2-1 a directed metric whose control median beats the songs is named")
    c.expect(per["summary"]["songs"]["random"]["above_median"] == ["m.conf"], "above-median names per generator")
    c.expect(rows[("m.guard", "chord")]["auc"] is None and "interval" not in rows[("m.desc", "chord")],
             "unknown values never read as 0; descriptors reported without interval or p")
    ids = [s["id"] for s in res["secondaries"]]
    c.expect(ids and all(i.startswith("E59.songs.") for i in ids) and len(ids) == 3,
             f"headline secondaries: the directed metric with known values, per generator: {ids}")
    c.expect(per["recorded"].get("status") == "not_estimable", "recorded sources absent -> recorded sets not_estimable")
    ne = res["secondary"]["headline_not_estimable"]
    c.expect(ne.get("m.guard") == {"songs/chord": 6, "songs/arpeggio": 6, "songs/random": 6}
             and ne.get("absent.metric") == {"songs/chord": 9, "songs/arpeggio": 9, "songs/random": 9}
             and res["secondary"]["headline"] == ["composite", "m.conf", "m.guard", "absent.metric"],
             f"a headline metric unknown after import stays in the list as not_estimable with its count: {ne}")
    c.expect(res["secondary"]["permutation"].startswith("not_computed"), "the AUC = 0.5 permutation is not computed")

    res, *_ = run("null")
    c.expect(res["outcome"] == "null" and res["primary"]["binding_generator"] == "arpeggio" and
             res["primary"]["p_raw"] > 0.05, f"US1-2 null: one generator like the songs: {res.get('reason')}")
    res, *_ = run("contrary")
    c.expect(res["outcome"] == "contrary" and "chord" in res.get("reason", ""), f"US1-3 contrary: {res.get('reason')}")
    res, sim, per, *_ = run("missing")
    c.expect(res["outcome"] == "not_estimable" and "no composite" in res["reason"] and res["coverage"] and
             res["secondaries"] and per["rows"], "US1-4 no composite -> not_estimable, secondaries still recorded")
    c.expect(not p_problems(res), "not_estimable result passes the p checks")
    res, sim, *_ = run("support", crash=("main-02",))
    bad = [x for x in res.get("coverage", []) if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and sim.excluded == [("main-02", "crash exit 3221225477")] and
             len(bad) == 1 + 6, f"a crash is excluded and listed; its controls are not observed: {bad}")
    res, sim, per, *_ = run("support", corp=fake_corpus())
    rec = per["recorded"]
    c.expect(set(rec) == {"claude", "local"} and rec["claude"]["plans"] == 4 and rec["local"]["plans"] == 3 and
             rec["claude"]["prompts"] == 2, f"US2-2 one reference set per provider, never pooled: {sorted(rec)}")
    c.expect(("c4", "plan file sha256 differs from its cell") in sim.excluded, "hash-mismatched plan excluded and listed")
    c.expect(any(s["id"].startswith("E59.claude.") for s in res["secondaries"]) and
             "cluster_bootstrap_ci" in rec["claude"]["composite"]["chord"]["method"],
             "recorded plans resampled by prompt cluster")
    c.expect(res["outcome"] == "support", "recorded sets do not change the primary")
    c.expect(res["secondary"]["prompt_clusters"] == {"claude": 2, "local": 2} and
             res["secondary"]["prompt_cluster_notes"] == ["claude: 2 prompt clusters present, not the planned 30",
                                                          "local: 2 prompt clusters present, not the planned 30"],
             f"cluster counts are the prompts present per provider, named when not 30: {res['secondary']['prompt_cluster_notes']}")
    mod.corpus = real_corpus

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and (Path(a.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
