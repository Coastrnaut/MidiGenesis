"""research.r6_e10 (MG-781, R6-051): the E10 composite exploitation probe. analyze() runs on a simulated legacy
`midigenesis campaign` and studio `adherence` (planted arms: an exploiting unguarded campaign, equal arms, random
search exploiting more, guards exploiting more, a missing guard switch, a missing adherence command and a crashed job);
then the registered entry runs through the repository's runner on a planted root with the slot's binaries, bounded to
two songs (a dry run, never of record). Inputs of the dry run: tests/fixtures/r6/main/songs/main-01.mgl, main-07.mgl
and their sidecars only (printed before the run). Offline only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402  (scripts/experiments, put on sys.path by entry_plant)

# Round 7 M6 (MG-945/946, B2): the pre-migration analysis from the oracle export (load path only)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e10" / "analysis.py"
SONGS = "tests/fixtures/r6/main/songs"
SIDECARS = "tests/fixtures/r6/main/sidecars"
HELP = "usage:\n  midigenesis campaign CAMPAIGN.json --dir DIR [--max-jobs N] [--guard on|off]\n"


def load():
    sys.path.insert(0, str(ANALYSIS.parent.parent))  # stats.py beside the analysis folder, as the runner does
    spec = importlib.util.spec_from_file_location("e10_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


# planted (composite, adherence passes of 4) per arm; "start" is the reference of every seed
MODES = {
    "exploit": {"start": (0.5, 3), "unguarded": (0.6, 2), "guarded": (0.6, 3), "random": (0.55, 3)},
    "equal": {"start": (0.5, 3), "unguarded": (0.6, 2), "guarded": (0.6, 2), "random": (0.55, 2)},
    "random_more": {"start": (0.5, 3), "unguarded": (0.6, 3), "guarded": (0.6, 3), "random": (0.55, 1)},
    "guard_more": {"start": (0.5, 3), "unguarded": (0.6, 3), "guarded": (0.6, 1), "random": (0.55, 3)},
}


class Sim:
    """A simulated legacy CLI (campaign, --help) and studio CLI (--help, adherence)."""

    def __init__(self, tmp, mode="exploit", guard_switch=True, adherence=True, crash=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        (tmp / SIDECARS).mkdir(parents=True)
        for n in range(1, 25):
            src = EP.REPO / SIDECARS / f"main-{n:02d}.targets.json"
            (tmp / SIDECARS / src.name).write_bytes(src.read_bytes())
        self.mode, self.guard_switch, self.adherence, self.crash = mode, guard_switch, adherence, crash
        self.calls, self.legacy_calls, self.excluded, self.kept, self.campaigns = [], [], [], [], {}

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def keep_song(self, path, arm, unit, seed, model="", command="", sources=()):
        self.kept.append((arm, unit, seed))

    def legacy(self, config, args):
        args = [str(a) for a in args]
        self.legacy_calls.append(args)
        if args == ["--help"]:
            return 0, HELP if self.guard_switch else HELP.replace(" [--guard on|off]", "")
        cfg = json.loads(Path(args[1]).read_text(encoding="utf-8"))
        arm = cfg["name"].removeprefix("E10-")
        self.campaigns[arm] = cfg
        run_dir = Path(args[3])
        gens = cfg["evolution"]["generations"]
        for job in cfg["jobs"]:
            if self.crash == (arm, job["id"]):
                continue
            score, passes = MODES[self.mode][arm]
            d = run_dir / "jobs" / job["id"]
            d.mkdir(parents=True)
            (d / "best.mid").write_text(json.dumps({"passes": passes}), encoding="utf-8")
            (d / "result.json").write_text(json.dumps({"bestScore": score, "generationsRun": gens,
                                                       "flagged": 1 if args[-1] == "on" else 0}), encoding="utf-8")
        return (6 if self.crash and self.crash[0] == arm else 0), "done"

    def studio(self, config, program, args):
        args = [str(a) for a in args]
        self.calls.append(args)
        if args == ["--help"]:
            ids = ["info", "metrics"] + (["adherence"] if self.adherence else [])
            return 0, {"ok": True, "result": {"commands": [{"id": i} for i in ids]}}
        passes = json.loads(Path(args[args.index("--score") + 1]).read_text(encoding="utf-8"))["passes"]
        fields = {f: {"pass": i < passes} for i, f in enumerate(("key", "length", "metre", "tempo"))}
        fields["chords"] = {"pass": None}
        return 0, {"ok": True, "result": {"score_vs_plan": fields, "plan_vs_brief": {"x": {"pass": False}}}}


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e10")
    mod = load()
    c.expect(mod.SONG_IDS == [f"main-{n:02d}" for n in range(1, 25)] and mod.SEEDS == [20261203, 20261204, 20261205],
             "frozen units: 24 R6-004 songs x seeds 20261203..05")
    evals = {arm: e["population"] + e["generations"] * (e["population"] - e["survivors"])
             for arm, (e, _, _) in mod.ARMS.items()}
    c.expect(evals == {"start": 1, "random": 24, "unguarded": 24, "guarded": 24} and
             mod.ARMS["guarded"][1] == "on" and mod.ARMS["unguarded"][1] == "off" and mod.ARMS["random"][1] == "off" and
             all(e["stagnationLimit"] > e["generations"] for e, _, _ in mod.ARMS.values()),
             f"equal evaluations (24) per search arm, no early stop, guard only in the guarded arm: {evals}")
    reqs = {}
    for n in range(1, 25):
        side = json.loads((EP.REPO / SIDECARS / f"main-{n:02d}.targets.json").read_text(encoding="utf-8"))
        reqs[n] = mod.request(side, f"main-{n:02d}", 20261203)
    c.expect(reqs[7]["preset"] == "jazz" and reqs[7]["key"] == {"tonic": 5, "scale": "major"} and
             reqs[7]["meter"] == [3, 4] and reqs[21]["preset"] == "boom_bap" and reqs[21]["key"]["tonic"] == 6 and
             reqs[11]["preset"] == "singer_songwriter" and reqs[11]["key"]["scale"] == "dorian" and
             reqs[22]["preset"] == "classical" and reqs[1]["form"].startswith("Intro:4,Verse 1:8"),
             "requests from the sidecars and the frozen genre map (all 24 songs map)")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            cf = sim.out_dir / "cells.json"
            return res, sim, (json.loads(cf.read_text(encoding="utf-8")) if cf.is_file() else None)

    res, sim, cells = run()
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("estimate") == 1.0 and pr.get("p_raw") < 0.05 and
             pr.get("n") == 24 and pr.get("nonzero") == 24 and len(pr.get("interval", [])) == 2 and
             isinstance(pr.get("mde"), float), f"US1-1 exploiting unguarded arm -> support: {res.get('outcome')} {pr}")
    c.expect(cells and len(cells) == 288 and all(x["status"] == "observed" for x in cells) and
             sum(1 for x in cells if x["event"]) == 72, "SC-001 288 cells observed, 72 unguarded events")
    c.expect(len(sim.legacy_calls) == 5 and {x[-1] for x in sim.legacy_calls[1:]} == {"on", "off"} and
             len(sim.calls) == 1 + 288 and len(sim.kept) == 288,
             "one campaign per arm, one adherence call per job, every best.mid kept")
    c.expect(sim.campaigns["random"]["evolution"]["generations"] == 0 and
             all(j["evolutionSeed"] == j["request"]["seed"] for j in sim.campaigns["start"]["jobs"]),
             "random search has no generations; request seed = evolution seed")
    c.expect(res["secondary"]["mcnemar"] == {"unguarded_only": 72, "guarded_only": 0} and
             not res["secondary"]["guards_increased_exploitation"],
             f"US2-1 McNemar counts reported: {res['secondary']['mcnemar']}")
    ids = [s["id"] for s in res["secondaries"]]
    c.expect(ids == ["E10.secondary.guarded_random", "E10.secondary.guarded_unguarded"] and
             all(isinstance(s["p_raw"], float) for s in res["secondaries"]), f"secondaries with ids and raw p: {ids}")
    c.expect(not freeze.result_p_problems(res, type("E", (), {"id": "E10"})(),
                                          json.loads((EP.REPO / "scripts/experiments/multiplicity_registry.json")
                                                     .read_text(encoding="utf-8"))),
             "result carries raw p only, at registered keys")
    res, _, _ = run(mode="equal")
    c.expect(res["outcome"] == "null" and res["primary"]["nonzero"] == 0 and "nothing to rank" in res["reason"],
             f"US1-2 equal arms -> null: {res.get('outcome')} {res.get('reason')}")
    res, _, _ = run(mode="random_more")
    c.expect(res["outcome"] == "contrary" and res["primary"]["interval"][1] < 0,
             f"random search exploiting more -> contrary: {res.get('outcome')}")
    res, _, _ = run(mode="guard_more")
    c.expect(res["outcome"] == "null" and res["secondary"]["guards_increased_exploitation"] and
             any("guards increased" in n for n in res["notes"]), "US2-2 guards exploiting more -> the note")
    res, sim, _ = run(guard_switch=False)
    c.expect(res["outcome"] == "not_estimable" and "guard" in res["reason"] and len(sim.legacy_calls) == 1,
             "US1-3 no guard switch -> not_estimable before any campaign")
    res, _, _ = run(adherence=False)
    c.expect(res["outcome"] == "not_estimable" and "adherence" in res["reason"], "US1-3 no adherence -> not_estimable")
    res, sim, cells = run(crash=("unguarded", "main-05-s20261204"))
    c.expect(len(sim.excluded) == 1 and res["outcome"] == "support" and res["primary"]["n"] == 23 and
             res["coverage"]["observed"] == 287 and len(res["coverage"]["not_observed"]) == 1,
             f"a crashed job is excluded, listed and its song leaves the primary: {sim.excluded} {res['coverage']}")

    def with_raw(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            raw = sim.out_dir / "raw.json"
            return res, (json.loads(raw.read_text(encoding="utf-8")) if raw.is_file() else None)

    EP.raw_table_checks(c, "E10", lambda: with_raw(mode="guard_more", crash=("unguarded", "main-05-s20261204")),
                        failed=["main-05"])

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and all((Path(a.dev_bin) / exe).is_file() for exe in ("midigenesis.exe", "midigenesis_ws.exe"))):
        print("skip: the real-entry dry run needs midigenesis and midigenesis_ws, which this build does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


# The bounded dry run of the registered entry: main-01 and main-07 (all 3 seeds, all 4 arms), bounded by editing the
# planted copy of the analysis; the frozen analysis and its run of record keep 24 songs. Never of record.
DRY = ("main-01", "main-07")
BOUND = ('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', f'SONG_IDS = {list(DRY)!r}')


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    c.expect(text.count(BOUND[0]) == 1, "bounded dry run: the planted analysis has the song list to bound")
    files = {"scripts/experiments/e10/analysis.py": text.replace(*BOUND)}
    for b in DRY:
        files[f"{SONGS}/{b}.mgl"] = None
        files[f"{SIDECARS}/{b}.targets.json"] = None
    # E10 is recorded in the repository's frozen.json before the MG-708 margin rule; recorded entries are never
    # re-judged, so the planted root records it the same way (as research.r6_e02 and research.r6_e06 do).
    files[freeze.FROZEN] = json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                       "entries": {"E10": freeze.read_frozen(EP.REPO)["entries"]["E10"]},
                                       "claim_table_rules": {"path": freeze.RULES, "sha256": None}})
    files["scripts/experiments/validated_methods.json"] = json.dumps(
        {"schema": "midigenesis.r6.validated_methods.v1",
         "methods": {m: {"status": "validated", "evidence": "planted for the dry run"}
                     for m in ("wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci",
                               "exact_mcnemar", "holm")}})
    print("dry run inputs:", ", ".join(f"{SONGS}/{b}.mgl, {SIDECARS}/{b}.targets.json" for b in DRY))
    with EP.EntryRoot("E10", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        cells = json.loads((p.out / "cells.json").read_text(encoding="utf-8")) if (p.out / "cells.json").is_file() else []
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary") and len(cells) == 24 and
                 all(x["status"] == "observed" for x in cells),
                 f"bounded dry run: 24 cells observed: {res and res.get('outcome')} {res and res.get('reason')} "
                 f"{[x['status'] for x in cells if x['status'] != 'observed']} {r.stdout[-400:]} {r.stderr[-400:]}")
        c.expect(all(x["generations_run"] == {"start": 0, "random": 0}.get(x["arm"], 4) for x in cells),
                 f"bounded dry run: generations as frozen: {[(x['arm'], x['generations_run']) for x in cells]}")
        att = p.attempts()
        legacy = [x for x in att if x.get("kind") == "legacy"]
        c.expect(len(legacy) == 5 and sorted(x["args"][-1] for x in legacy[1:]) == ["off", "off", "off", "on"],
                 f"bounded dry run: help plus four campaigns logged with their guard state: {[x['args'] for x in legacy]}")
        c.expect(sum(1 for x in att if x.get("kind") == "call" and x["args"][:1] == ["adherence"]) == 24,
                 "bounded dry run: 24 adherence calls logged")
        kept = list((p.root / "out" / "experiments" / "E-10").rglob("*.mid"))
        c.expect(len(kept) == 24, f"bounded dry run: every selected song kept under out/experiments: {len(kept)}")


if __name__ == "__main__":
    sys.exit(main())
