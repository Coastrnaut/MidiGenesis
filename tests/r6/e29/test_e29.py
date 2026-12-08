"""research.r6_e29 and research.r6_e29_dry_run (MG-787, R6-097): the E29 loop vs best-of-N analysis.

Default: analyze() runs on a simulated studio CLI (workspace import, `auto run` per arm with planted per-evaluation
checks, `auto log`, `auto curve`) for the spec's scenarios: L better (support), tie (null), O better (contrary), a
seed-insensitive fixture set (census k < 5: not testable), a build without `studio auto run`, a seam id read by the
loop (dropped from the guard report), identical L and R traces (by_construction), the stop-rule table and rerun
census, a crash (excluded and listed) and the recorded-plan stratum (absent sources, sha256 mismatch, ITT vs per
protocol). `--dry`: the registered entry runs through the repository's runner on a planted root bounded to one brief and
one seed with the slot's binaries (a dry run, never of record). Offline only."""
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

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e29" / "analysis.py"  # MG-933 B2: the oracle export
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
PLAN_CHECKS = ("brief.tempo", "brief.metre", "brief.length", "brief.sections")


def load():
    spec = importlib.util.spec_from_file_location("e29_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def single(brief, seed, flat=False):
    """The planted note-level outcome (key, chord fit) of the realisation of `brief` at `seed`."""
    rng = random.Random(f"{brief}" if flat else f"{brief}|{seed}")
    return [rng.random() < 0.35, rng.random() < 0.35]


class Sim:
    """A simulated studio host. mode: L_better (located repair fixes one failed note check per evaluation), tie (the
    loop resamples like O), O_better (the loop never improves on its first realisation), flat (outcomes do not depend
    on the seed), no_command, same_lr (R repeats the loop exactly). seam: the loop's checks carry seam.energy_jump.
    crash: a run key (brief|seed|arm) whose `auto run` crashes."""

    def __init__(self, tmp, seeds, mode="L_better", seam=False, crash=None):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root, self.bin_dirs, self.seeds, self.fallback_active = EP.REPO, {"release": tmp}, seeds, False
        self.mode, self.seam, self.crash = mode, seam, crash
        self.ws, self.runs, self.excluded, self.calls, self.songs = {}, {}, [], [], []

    def check(self, *a):
        pass

    def keep_song(self, path, arm, unit, seed, model="", command="", sources=()):
        assert Path(path).suffix == ".mid" and Path(path).is_file()
        self.songs.append((arm, unit, str(seed)))

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def workspace_import(self, config, source, into, seed):
        assert config == "release"
        self.ws[str(into)] = {"brief": Path(source).stem, "n": 0}
        return 0, {"ok": True}

    def evaluation(self, brief, seed, note, idx):
        checks = [{"id": "brief.key", "satisfied": note[0]}, {"id": "chord_fit.bass", "satisfied": note[1]}]
        checks += [{"id": c, "satisfied": True} for c in PLAN_CHECKS]
        if self.seam:
            checks.append({"id": "seam.energy_jump", "satisfied": True})
        failed = sum(1 for c in checks if not c["satisfied"])
        return {"revision": f"{brief}|{seed}|{idx}|{note[0]:d}{note[1]:d}", "checks": checks,
                "satisfied_hard": len(checks) - failed, "hard_total": len(checks), "failed_distance": failed,
                "guard_flagged": False, "seams": {"energy_jump": 0.25, "density_jump": 0.5}}

    def trace(self, brief, arm, seed, budget, stop):
        flat = self.mode == "flat"
        if arm == "single":
            return [self.evaluation(brief, seed, single(brief, seed, flat), 0)]
        cap = budget if stop is None else min(budget, json.loads(stop)["max_iterations"] + 1)
        resample = arm == "resample" or (arm in ("loop", "greedy") and self.mode == "tie")
        if arm == "resample" and self.mode == "same_lr":
            resample = False
        out, note = [], single(brief, seed, flat)
        for i in range(cap):
            if i:
                if resample:
                    note = single(brief, seed + i, flat)
                elif self.mode != "O_better" and False in note:
                    note = list(note)
                    note[note.index(False)] = True
            out.append(self.evaluation(brief, seed, note, i if resample else f"L{i}"))
            if all(note):
                break
        return out

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        w = self.ws[args[args.index("--project") + 1]]
        if args[0] == "export":
            assert args[args.index("--format") + 1] == "mid" and args[args.index("--branch") + 1].startswith("auto/run-")
            out = Path(args[args.index("--out") + 1])
            assert out.is_dir()  # the studio refuses a missing output folder
            (out / "song.mid").write_bytes(b"MThd")
            return 0, {"ok": True, "result": {"outcome": "exported"}}
        if args[:2] == ["auto", "run"]:
            if self.mode == "no_command":
                return 2, {"ok": False, "error": {"code": "studio.usage.unknown_command"}}
            arm, seed = args[args.index("--arm") + 1], int(args[args.index("--seed") + 1])
            if self.crash == f"{w['brief']}|{seed}|{arm}":
                return 3221225477, None
            budget = json.loads(args[args.index("--budget") + 1])["evaluations"]
            stop = args[args.index("--stop") + 1] if "--stop" in args else None
            w["n"] += 1
            evals = self.trace(w["brief"], arm, seed, budget, stop)
            steps = []
            for i, e in enumerate(evals):
                steps.append({"kind": "check", "evaluation": e})
                if i + 1 < len(evals) and arm != "resample":
                    steps.append({"kind": "locate", "fault": {"code": "auto.note.chord_fit"}})
            self.runs[(id(w), w["n"])] = steps
            return 0, {"ok": True, "result": {"run": w["n"], "branch": f"auto/run-{w['n']}", "outcome": "satisfied" if evals[-1]["failed_distance"] == 0
                                                else "max_iterations"}}
        steps = self.runs[(id(w), int(args[args.index("--run") + 1]))]
        if args[:2] == ["auto", "log"]:
            return 0, {"ok": True, "result": {"records": [{"step": s} for s in steps]}}
        assert args[:2] == ["auto", "curve"], args
        return 0, {"ok": True, "result": {"points": [{} for s in steps if s["kind"] == "check"]}}


def no_sources(mod):
    mod.corpus = types.SimpleNamespace(missing_local_sources=lambda root: ["planted/absent"])


def fake_corpus(mod, tmp):
    side = tmp / "attrs.json"
    side.write_text(json.dumps({"prompts": [{"id": "p1"}]}), encoding="utf-8")
    recs = [{"id": "c1", "arm": "claude-direct-mgl", "provider": "claude", "label": "opus 2026-12-01", "prompt": "p1",
             "seed": 7, "grade": "bindable", "reason": None, "plan_file": "tests/fixtures/r6/main/songs/main-01.mgl"},
            {"id": "c2", "arm": "claude-direct-mgl", "provider": "claude", "label": "opus 2026-12-01", "prompt": "p1",
             "seed": 8, "grade": "unbindable", "reason": None, "plan_file": ""},
            {"id": "c3", "arm": "claude-direct-mgl", "provider": "claude", "label": "opus 2026-12-01", "prompt": "p1",
             "seed": 9, "grade": "bindable", "reason": "mgl_sha256_mismatch", "plan_file": ""}]
    mod.corpus = types.SimpleNamespace(
        missing_local_sources=lambda root: [], LLM_ARMS=("claude-direct-mgl",), TUNING_SIDECAR=str(side),
        brief_targets=lambda a: {"schema": "midigenesis.r6.brief_targets.v1"},
        load=lambda root: types.SimpleNamespace(iter_records=lambda kind: list(recs)))


def simulate(c, mod, scenario, **kw):
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        if kw.pop("recorded", False):
            fake_corpus(mod, tmp)
        else:
            no_sources(mod)
        sim = Sim(tmp, [1, 2, 3], mode=scenario, **kw)
        res = mod.analyze(sim)
        files = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
        sim.traces_written = (sim.out_dir / "traces.jsonl").is_file()
        return res, sim, files


def main(argv=None) -> int:
    a = EP.args(argv)
    if argv is None and "--dry" in sys.argv:
        return dry(a)
    c = EP.Checks("r6_e29")
    mod = load()
    c.expect(len(mod.SONG_IDS) == 24 and mod.BUDGET == 12 and mod.TRACE_BUDGET == 24 and mod.N_O == 12 and
             mod.CASES == 48 and mod.CENSUS_MIN == 5, "registered design: 24 briefs, budget 12/24, best-of-12, 48 cases")
    mod.SONG_IDS = [f"main-{n:02d}" for n in range(1, 9)]
    mod.CASES = 6

    res, sim, files = simulate(c, mod, "L_better")  # US1 AS1
    p = res.get("primary") or {}
    c.expect(res["outcome"] == "support" and p.get("estimate", 0) > 0 and p.get("p_raw", 1) < 0.05 and
             p.get("n_units") == 8 and p.get("census_k", 0) >= 5,
             f"US1-1 L reaches satisfaction earlier: support: {res['outcome']} {res.get('reason')} {p}")
    c.expect(p.get("method") == "wilcoxon_signed_rank_exact" and len(p.get("interval") or []) == 2 and
             "mde" in p, "primary carries method, 95% interval and MDE")
    c.expect(set(files) == {"anytime-curves.json", "stop-rules.json", "repair-vs-resample.json",
                          "objective-seam-ids.json", "raw.json"} and
             sim.traces_written, f"result tables and traces written: {sorted(files)}")
    curves = files["anytime-curves.json"]
    c.expect(curves["L"][-1] >= curves["O"][0] and all(x <= y + 1e-12 for x, y in zip(curves["L"], curves["L"][1:])),
             "anytime curves: best-so-far is monotone per arm")
    o_runs = [x for x in sim.calls if x[:2] == ["auto", "run"] and x[x.index("--arm") + 1] == "single"]
    c.expect(len(o_runs) == 8 * 3 * 12,
             f"O is 12 single runs per cell at seeds s..s+11: {len(o_runs)}")
    stops = files["stop-rules.json"]
    names = {r["rule"] for r in stops["rows"]}
    c.expect({"fixed-1", "fixed-2", "fixed-3", "fixed-4", "fixed-8", "patience-1-0.0", "patience-3-0.01", "D",
              "oracle"} <= names and len(names) == 13, f"US2-3 stop-rule table has the 13 registered rules: {names}")
    rc = stops["rerun_census"]
    c.expect(rc["cells"] == 3 and rc["reproduced"] == 3, f"US2-3 10% rerun census reproduces the traces: {rc}")
    fc = files["repair-vs-resample.json"]
    c.expect(fc["n"] == 6 and all(x["label"] == "contrast" for x in fc["cases"]) and
             fc["mcnemar"]["b_l_only"] >= 1 and len(fc["restored_per_round"]["l"]) == 4,
             f"failed-constraint cases: L restores by round 2, per-round shares: {fc['mcnemar']}")
    runs = sum(1 for x in sim.calls if x[:2] == ["auto", "run"])
    c.expect(len(sim.songs) == runs and ("L", "main-01", "1") in sim.songs and ("L-trace", "main-01", "1") in sim.songs
             and ("S-o3", "main-01", "4") in sim.songs, f"FR-009 one kept song per realised run: {len(sim.songs)} of {runs}")
    g = res["secondary"]["guards"]
    c.expect(files["objective-seam-ids.json"] == {"objective_seam_ids": g["objective_seam_ids"],
                                                  "guard_ids": g["guard_ids"]},
             "FR-006 objective-seam-ids.json beside the result lists the seam ids and the guard ids")
    c.expect(g["objective_seam_ids"] == [] and "seam.energy_jump" in g["guard_ids"] and
             "recurrence.exact_ceiling" in g["guard_ids"], f"guard report without loop seam ids: {g['guard_ids']}")
    c.expect(res["secondary"]["faults"]["L"].get("auto.note.chord_fit", 0) > 0 and
             res["secondary"]["recorded_plan_stratum"]["outcome"] == "not_estimable",
             "fault counts per code; recorded stratum not_estimable without sources (US3 AS1)")
    c.expect({x["id"] for x in res["secondaries"]} == {"L-R", "L-G", "L-S", "repair_vs_resample.mcnemar"} and
             "p_less" not in res["primary"] and "holm" not in json.dumps(res).lower(),
             "secondaries L-R, L-G, L-S and the McNemar test carry one raw p each under an id; no adjusted value")

    res, _, _ = simulate(c, mod, "tie")  # US1 AS2
    c.expect(res["outcome"] == "null" and res["primary"]["estimate"] == 0 and "mde" in res["primary"],
             f"US1-2 equal AUC: null with MDE: {res['outcome']} {res.get('primary', {}).get('estimate')}")
    res, _, _ = simulate(c, mod, "O_better")  # US1 AS3
    c.expect(res["outcome"] == "contrary", f"US1-3 O above L: contrary: {res['outcome']} {res.get('primary')}")
    res, _, _ = simulate(c, mod, "flat")  # US1 AS4
    c.expect(res["outcome"] == "not_estimable" and "not testable on this fixture set" in res["reason"] and
             res["primary"]["census_k"] == 0, f"US1-4 census k < 5: not testable: {res.get('reason')}")
    res, sim, _ = simulate(c, mod, "no_command")  # US1 AS5
    c.expect(res["outcome"] == "not_estimable" and "auto run" in res["reason"] and res["coverage"],
             f"US1-5 no studio auto run: not_estimable with coverage: {res.get('reason')}")

    res, _, _ = simulate(c, mod, "L_better", seam=True)  # US2 AS1
    g = res["secondary"]["guards"]
    c.expect(g["objective_seam_ids"] == ["seam.energy_jump"] and "seam.energy_jump" not in g["guard_ids"] and
             "seam.density_jump" in g["guard_ids"] and not set(g["objective_seam_ids"]) & set(g["guard_ids"]),
             f"US2-1 a seam id read by the loop is listed and dropped from the guard report: {g}")
    res, _, files = simulate(c, mod, "same_lr")  # US2 AS2
    fc = files["repair-vs-resample.json"]
    c.expect(fc["n"] == 6 and fc["by_construction"] == 6 and fc["mcnemar"]["b_l_only"] == 0 and
             fc["mcnemar"]["c_r_only"] == 0, f"US2-2 identical L and R traces are by_construction: {fc['mcnemar']}")
    res, sim, _ = simulate(c, mod, "L_better", crash="main-02|2|loop")  # US2 AS4
    c.expect(("main-02|2|L|main", "crash exit 3221225477") in sim.excluded and
             any(x["status"] == "excluded" for x in res["coverage"]),
             f"US2-4 a crash is excluded and listed: {sim.excluded[:3]}")
    EP.raw_table_checks(c, "E29", lambda: (lambda r: (r[0], r[2].get("raw.json")))(
        simulate(c, mod, "L_better", crash="main-02|2|loop")), failed=["main-02"])

    res, sim, _ = simulate(c, mod, "L_better", recorded=True)  # US3 AS2, AS3
    rs = res["secondary"]["recorded_plan_stratum"]
    grp = rs.get("groups", {}).get("claude|opus 2026-12-01", {})
    c.expect(rs["outcome"] == "descriptive" and rs["excluded"] == ["c3"] and ("c3", "plan file sha256 differs from "
             "its cell") in sim.excluded, f"US3-2 sha256 mismatch excluded and listed: {rs.get('excluded')}")
    c.expect(grp.get("itt_cells") == 3 and grp.get("per_protocol_cells") == 1 and grp.get("mean_auc_l") is not None,
             f"US3-3 ITT and per-protocol counts apart, labelled with model and date: {grp}")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")
    return c.done()


BOUNDS = [('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONG_IDS = ["main-01"]')]


def dry(a) -> int:
    c = EP.Checks("r6_e29_dry_run")
    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e29/analysis.py": text, "tests/fixtures/r6/main/songs/main-01.mgl": None,
             "tests/fixtures/r6/main/sidecars/main-01.targets.json": None}
    for rel in ("scripts/experiments/stats.py", "scripts/experiments/corpus.py",
                "scripts/experiments/corpus_sources.json", "scripts/experiments/prompt_attributes.json",
                "scripts/experiments/validated_methods.json"):
        files[rel] = None
    with EP.EntryRoot("E29", files, recorded=True) as p:  # the recorded hash (freeze never re-judges it)
        r, res = p.run("--seeds", "20261203", dev_bin=a.dev_bin)
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary", "not_estimable"),
                 f"bounded dry run: an outcome word: {res and res.get('outcome')} {res and res.get('reason')} "
                 f"{r.stdout[-400:]} {r.stderr[-800:]}")
        if res is None:
            return c.done()
        c.expect(res.get("outcome") != "not_estimable" or "not testable on this fixture set" in (res.get("reason") or ""),
                 f"one brief: only the census can make it not_estimable: {res.get('reason')}")
        for f in ("anytime-curves.json", "stop-rules.json", "repair-vs-resample.json", "traces.jsonl",
                  "objective-seam-ids.json"):
            c.expect((p.out / f).is_file(), f"bounded dry run wrote {f}")
        traces = [json.loads(x) for x in (p.out / "traces.jsonl").read_text(encoding="utf-8").splitlines() if x]
        c.expect({t["arm"] for t in traces} == {"L", "R", "G", "S", "O", "L24"} and
                 all(t["status"] == "ok" and t["evaluations"] >= 1 for t in traces),
                 f"every arm ran on the real studio auto commands: {[(t['arm'], t['status']) for t in traces]}")
        o = next(t for t in traces if t["arm"] == "O")
        c.expect(o["evaluations"] == 12, f"O holds 12 realisations: {o['evaluations']}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")
        runs = sum(1 for t in traces if t["arm"] != "O") + 11 + 1  # O: S plus 11 single runs; 1 rerun-census cell
        c.expect((man.get("songs") or {}).get("count") == runs,
                 f"FR-009 one exported song kept per realised run: {man.get('songs')} of {runs}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
