"""research.r6_e09 (MG-780, R6-050): the E09 seed-variance check. analyze() runs on a simulated studio CLI (planted
brief-dominated, seed-dominated, missing-command, crash and constant cases); then the registered entry runs through the
repository's runner on a planted root with the slot's binaries, bounded to two briefs and two seeds (a dry run, never of
record). Offline only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# Round 7 M6 (MG-945/946, B2): the pre-migration analysis from the oracle export (load path only)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e09" / "analysis.py"
SONGS = "tests/fixtures/r6/main/songs"
SIM_BRIEFS = ["main-01", "main-02", "main-03", "main-13", "main-15", "main-20"]


def load():
    sys.path.insert(0, str(ANALYSIS.parent.parent))  # stats.py beside the analysis folder, as the runner does
    spec = importlib.util.spec_from_file_location("e09_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI: catalog, `lab rank` composite scores per seed and `metrics` per brief and seed."""

    def __init__(self, tmp, mode="brief", catalog=("lab rank", "metrics"), crash=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        (tmp / SONGS).mkdir(parents=True)
        for b in SIM_BRIEFS:
            (tmp / SONGS / f"{b}.mgl").write_text(f"// {b}\n", encoding="utf-8")
        self.mode, self.catalog, self.crash = mode, catalog, crash
        self.calls, self.excluded = [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def score(self, brief, seed):
        i, k = SIM_BRIEFS.index(brief), seed - 20261203
        if self.mode == "const":
            return 0.5
        if self.mode == "seed":  # seed noise dominates: brief adds almost nothing
            return 0.5 + 0.001 * i + 0.1 * ((k * 7 + i * 3) % 5)
        return 0.1 * i + 0.001 * ((k * 7 + i * 3) % 5)  # briefs far apart, tiny seed noise

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c} for c in self.catalog]}}
        seed = int(args[args.index("--compile-seed" if args[0] == "lab" else "--seeds") + 1])
        if args[0] == "lab":
            if self.crash == seed:
                return 3221225477, None
            briefs = sorted(p.stem for p in Path(args[args.index("--pool") + 1]).glob("*.mgl"))
            return 0, {"ok": True, "result": {"objectives": [{"metric": "m.a", "sense": "more", "weight": 1.0}],
                                              "ranking": {"order": [{"id": f"{b}.mgl", "score": self.score(b, seed)}
                                                                    for b in briefs]}}}
        brief = Path(args[args.index("--input") + 1]).stem
        vals = {"m.a": self.score(brief, seed), "m.const": 1.0,
                "m.null": None if brief == "main-01" and seed % 2 else 0.2 * SIM_BRIEFS.index(brief) + 0.01 * (seed % 3)}
        return 0, {"ok": True, "result": {"values": vals}}


# The bounded dry run of the registered entry: two briefs and two seeds, bounded by editing two lines of the planted copy
# of the analysis (the frozen analysis and its run of record keep 24 briefs and 20 seeds). Never of record.
BOUNDS = [('BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]', 'BRIEFS = ["main-01", "main-13"]'),
          ("SEEDS = [20261203 + k for k in range(20)]", "SEEDS = [20261203, 20261204]")]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e09/analysis.py": text}
    for b in ("main-01", "main-13"):
        files[f"{SONGS}/{b}.mgl"] = None
    with EP.EntryRoot("E09", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and (res.get("outcome") in ("support", "contrary") or
                                  (res.get("outcome") == "not_estimable" and "undefined" in res.get("reason", "")))
        c.expect(ok, f"bounded dry run: composite observed for 2 x 2 cells: {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-400:]}")
        pm = p.out / "per-metric.json"
        rows = json.loads(pm.read_text(encoding="utf-8"))["metrics"] if pm.is_file() else []
        c.expect(len(rows) > 50 and all("known" in x for x in rows), f"bounded dry run: per-metric.json rows: {len(rows)}")
        calls = [x["args"][:2] for x in p.attempts() if x.get("kind") == "call"]
        c.expect(calls.count(["lab", "rank"]) == 2 and calls.count(["metrics", "--input"]) == 4,
                 f"bounded dry run: 2 rank calls and 4 metrics calls: {calls}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e09")
    mod = load()
    c.expect(len(mod.BRIEFS) == 24 and mod.SEEDS == list(range(20261203, 20261223)) and mod.THRESHOLD == 0.5,
             "E09 sizes, seeds 20261203 + k (k = 0..19) and the frozen threshold")
    c.expect(mod.RELATED_DROP == ("main-03", "main-15"), "sensitivity drops one song of each related pair")
    mod.BRIEFS, mod.SEEDS = list(SIM_BRIEFS), mod.SEEDS[:6]

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            pm = sim.out_dir / "per-metric.json"
            return res, sim, (json.loads(pm.read_text(encoding="utf-8")) if pm.is_file() else None)

    res, sim, pm = run()
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("estimate", 0) > 0.9 and len(pr.get("interval", [])) == 2,
             f"US1-1 brief-dominated -> support with interval: {res.get('outcome')} {pr.get('estimate')}")
    c.expect(pr.get("mde", "").startswith("not_applicable") and "p_raw" not in pr, "check: no p")
    c.expect(pr.get("n_briefs") == 6 and pr.get("n_seeds") == 6, "units: briefs x seeds")
    sens = res["secondary"]["related_pair_sensitivity"]
    c.expect(sens["n_briefs"] == 4 and sens["estimate"] is not None and sens["label"].startswith("sensitivity"),
             "related-pair sensitivity labelled, without main-03 and main-15")
    rank = [x for x in sim.calls if x[:2] == ["lab", "rank"]]
    c.expect([x[x.index("--compile-seed") + 1] for x in rank] == [str(s) for s in mod.SEEDS] and
             all(x[x.index("--ranker") + 1] == "composite" for x in rank), "one composite rank call per seed")
    by_id = {r["id"]: r for r in pm["metrics"]}
    c.expect(by_id["m.a"]["icc"] > 0.9 and by_id["m.a"]["known"] == 36, "US2-1 per-metric ICC and known count")
    c.expect(by_id["m.null"]["known"] == 33 and by_id["m.null"]["icc"] is not None, "US2-2 null cells missing, not 0")
    c.expect(by_id["m.const"]["icc"] is None and "no variance" in by_id["m.const"]["reason"] and
             by_id["m.const"]["seed_sd"] == 0, "US2-2 constant metric: ICC null with its reason")

    res, _, _ = run(mode="seed")
    c.expect(res["outcome"] == "contrary" and res["primary"]["estimate"] < 0.5 and "seed noise" in res["reason"],
             f"US1-2 seed-dominated -> contrary: {res.get('outcome')} {res.get('primary', {}).get('estimate')}")
    res, _, _ = run(mode="const")
    c.expect(res["outcome"] == "not_estimable" and "undefined" in res["reason"] and
             res["secondary"]["seed_insensitive_briefs"]["count"] == 6, "all equal -> not_estimable; 6 insensitive")
    res, sim, _ = run(catalog=("metrics",))
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1 and res["coverage"],
             "US1-3 no lab rank -> not_estimable after the catalog only")
    res, sim, _ = run(crash=20261205)
    bad = [x for x in res.get("coverage", []) if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and len(sim.excluded) == 1 and len(bad) == 6,
             f"crash excluded and listed: {sim.excluded} {len(bad)}")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
