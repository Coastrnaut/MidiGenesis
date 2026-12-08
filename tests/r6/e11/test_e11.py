"""research.r6_e11 (MG-782, R6-052): the E11 selection census. The whole analyze() path runs against a simulated studio
CLI (planted rankings, no process); the registered entry then runs through the repository's runner on a planted root
with the slot's binaries (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# Round 7 M6 (MG-945/946, B2): the pre-migration analysis from the oracle export (load path only)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e11" / "analysis.py"
RANK_CMD = {"id": "lab rank", "params_schema": {"properties": {"pool": {}, "ranker": {}}}}


def load():
    sys.path.insert(0, str(ANALYSIS.parent.parent))  # stats.py, as the runner provides it
    spec = importlib.util.spec_from_file_location("e11_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI: catalog, adherence and `lab rank` with planted gaps."""

    def __init__(self, tmp, rank=True, missing=None, crash=None, hole=False, plan_pass="pass", objectives=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.objectives = objectives  # chore C29: "drop" removes the key from main-05-a|composite, a list replaces it
        self.bin_dirs = {"release": tmp}
        self.rank, self.missing, self.crash, self.hole, self.plan_pass = rank, missing, crash, hole, plan_pass
        self.calls, self.excluded = [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [RANK_CMD] if self.rank else [{"id": "info"}]}}
        if args[0] == "adherence":
            return 0, {"ok": True, "result": {"outcome": self.plan_pass}}
        pool, ranker = Path(args[args.index("--pool") + 1]).name, args[args.index("--ranker") + 1]
        cell = f"{pool}|{ranker}"
        if cell == self.crash:
            return 3221225477, None
        if cell == self.missing:
            return 0, {"ok": True, "result": {"ranking": {"order": []}}}
        order = []
        for i in range(32):  # objective a rises with i, b falls: conflicting objectives (the real `lab rank` shape)
            vals = [i / 32, (32 - i) / 32]
            if self.hole and i == 0:
                vals[1] = None
            order.append({"id": f"cand-{i:02d}.mgl", "values": vals, "unknown": ["b"] if vals[1] is None else []})
        if ranker == "composite":
            order.reverse()
        objs = [{"metric": "a", "sense": "more", "weight": 1}, {"metric": "b", "sense": "less", "weight": 1}]
        res = {"ranker": ranker, "objectives": objs, "candidates": [c["id"] for c in order],
               "ranking": {"objectives": objs, "order": order},
               "missing_objectives": [{"id": "cand-00.mgl", "objectives": ["b"]}] if self.hole else []}
        if self.objectives is not None and cell == "main-05-a|composite":
            if self.objectives == "drop":
                del res["objectives"]
            else:
                res["objectives"] = self.objectives
        return 0, {"ok": True, "result": res}


FIXTURES = Path(__file__).parent / "fixtures"


def real_fixture(c, mod):
    """Chore C21, research condition 9: `studio lab rank` captured from real output on a development pool (the four
    tests/fixtures/album songs, compile seed 20261203). Every key E11 reads is present, all four cells are observed
    and the non-dominated set equals the product's own first front."""
    envs = {r: json.loads((FIXTURES / f"lab-rank-dev-{r}.json").read_text(encoding="utf-8")) for r in mod.RANKERS}
    for r, env in envs.items():
        res = env["result"]
        order = (res.get("ranking") or {}).get("order") or []
        c.expect(isinstance(res.get("ranking"), dict) and order and all("id" in x and "values" in x for x in order) and
                 all({"metric", "sense"} <= set(o) for o in res.get("objectives") or [{}]),
                 f"condition 9: real lab rank ({r}) has ranking.order with id and values, objectives with metric, sense")

    class Ctx:
        def studio(self, config, program, args, request=None, timeout=300):
            return 0, envs[args[args.index("--ranker") + 1]]

        def exclude(self, *a):
            raise AssertionError(a)
    pool = {"id": "dev-a"}
    cells = {}
    for r in mod.RANKERS:
        status, res = mod.rank_cell(Ctx(), pool, r, "pool")
        c.expect(status == "observed", f"chore C21: the real {r} ranking is observed, not missing_output: {status}")
        cells[r] = res
    row = mod.census_pool(pool, cells, True)
    comp = envs["composite"]["result"]["ranking"]["order"]
    first = min(x["front"] for x in comp)
    want = {x["id"] for x in comp if x["front"] == first}
    names = [o["metric"] for o in envs["composite"]["result"]["objectives"]]
    cands = [dict(x, objectives=dict(zip(names, x["values"]))) for x in comp]
    got = mod.non_dominated(cands, names, dict(mod.objectives_of(envs["composite"]["result"])))
    c.expect(got == want and row["missingness"] is not None and len(row["kendall"]) == len(names) * (len(names) - 1) // 2
             and set(row["top_pass"].values()) == {True},
             f"chore C21: non-dominated set from the printed values equals the product's first front: {got} vs {want}")


def pool_fixture(c, mod):
    """Chore C28, research condition 9: `studio lab rank --pool DIR` on a pool.json {plan, seeds} pool (the runner's own
    pool form) captured from real output of the slot's Release build on a development pool (tests/fixtures/mgl/genres/
    pop.mgl at seeds 1..32). Every key the runner reads is present for all four rankers, 32 candidates are ranked, and
    the cells are observed by rank_cell; a fixture that lost a key fails here."""
    for r in mod.RANKERS:
        env = json.loads((FIXTURES / f"lab-rank-pool-dev-{r}.json").read_text(encoding="utf-8"))
        res = env["result"]
        order = (res.get("ranking") or {}).get("order") or []
        pool = res.get("pool") or {}
        c.expect(len(order) == 32 and all("id" in x and "values" in x for x in order) and len(res.get("candidates") or []) == 32
                 and all({"metric", "sense"} <= set(o) for o in res.get("objectives") or [{}])
                 and pool.get("mode") == "plan_seeds" and pool.get("source") == "pool.json" and pool.get("compiled") == 32
                 and pool.get("excluded") == [] and isinstance(res.get("missing_objectives"), list),
                 f"chore C28 condition 9: real lab rank pool ({r}) keys present, 32 candidates: {sorted(res)} {sorted(pool)}")

        class Ctx:
            def studio(self, config, program, args, request=None, timeout=300):
                return 0, env

            def exclude(self, *a):
                raise AssertionError(a)
        status, got = mod.rank_cell(Ctx(), {"id": "dev-pool"}, r, "pool")
        c.expect(status == "observed" and got is not None, f"chore C28: the real {r} pool ranking is observed: {status}")


def has_rank(dev_bin) -> bool:
    exe = Path(dev_bin) / "midigenesis_ws.exe"
    if not exe.is_file():
        return False
    r = subprocess.run([str(exe), "studio", "--help", "--json"], capture_output=True, text=True, timeout=120)
    try:
        return any(cmd.get("id") == "lab rank" for cmd in json.loads(r.stdout)["result"]["commands"])
    except (ValueError, KeyError, TypeError):
        return False


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e11")
    mod = load()
    c.expect(len(mod.pools()) == 48 and all(len(p["seeds"]) == 32 for p in mod.pools()), "FR-002 48 pools of 32")
    seeds = [s for p in mod.pools() if p["song"] == "main-01" for s in p["seeds"]]
    c.expect(len(set(seeds)) == 64, "blocks a and b of one song use 64 distinct seeds")
    c.expect(mod.tau([1, 2, 3], [3, 2, 1]) == -1.0 and mod.tau([1, 2, None], [1, 2, 5]) == 1.0,
             "Kendall tau-b of reversed and equal orders")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            return mod.analyze(sim), sim

    res, sim = run()  # complete census
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("n_pools") == 48 and len(res["coverage"]) == 192,
             f"US1-1 complete census: {res.get('outcome')} {res.get('reason')}")
    c.expect(pr.get("discordant_pools") == 0 and all(v["rate"] == 1.0 for v in pr["by_ranker"].values()),
             "plan-level pass: 0 discordant pools, every top pick passes")
    c.expect(pr.get("mde", "").startswith("not_applicable") and "interval" not in pr and "p_raw" not in pr,
             "census: no interval, no p")
    c.expect(res["secondary"]["conflict_pools"] == 48, "opposed objectives flagged as conflict in every pool")
    c.expect(len(sim.calls) == 1 + 48 * 5, f"catalog + per pool 1 adherence + 4 rankings: {len(sim.calls)}")

    res, _ = run(plan_pass="fail")  # chore C21: no per-candidate pass is printed; the plan-level value is used
    c.expect(res["primary"]["discordant_pools"] == 0 and all(v["rate"] == 0.0 for v in res["primary"]["by_ranker"].values()),
             "chore C21: the top pick's pass is the plan-level adherence value (a failing plan: rate 0)")

    res, _ = run(hole=True)
    c.expect(res["secondary"]["by_pool"][0]["missingness"] == round(1 / 64, 6), "missingness = missing / (32 x 2)")

    res, _ = run(missing="main-07-a|chebyshev")  # US1-2
    bad = [x for x in res.get("coverage", []) if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and len(bad) == 1 and bad[0]["pool"] == "main-07-a",
             f"US1-2 missing ranking named: {bad}")
    res, sim = run(crash="main-12-b|pareto")
    bad = [x for x in res.get("coverage", []) if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and sim.excluded and bad[0]["status"].startswith("excluded"),
             f"crash excluded, counted and listed: {sim.excluded}")
    res, sim = run(rank=False)  # US1-3
    c.expect(res["outcome"] == "not_estimable" and len(res["coverage"]) == 192 and len(sim.calls) == 1
             and {x["status"] for x in res["coverage"]} == {"no_rank_command"}, "US1-3 no lab rank -> 192 rows")

    try:  # chore C29 item 4: a missing objectives key is a runner failure naming the key and the cell
        run(objectives="drop")
        c.expect(False, "chore C29: a lab rank output without objectives must raise, not read as no objectives")
    except KeyError as ex:
        c.expect("objectives" in str(ex) and "main-05-a|composite" in str(ex),
                 f"chore C29: the missing objectives key is named with its cell: {ex}")
    res, _ = run(objectives=[])  # an emitted empty list is reported as it is
    row = next(r for r in res["secondary"]["by_pool"] if r["pool"] == "main-05-a")
    c.expect(res["outcome"] == "support" and row["missingness"] is None and row["kendall"] == {}
             and row["random_expected"] == 0.0, f"chore C29: an empty objectives list is reported as it is: {row}")

    mod.FIGURES = {"discordant_pools": 3}  # US1-4
    res, _ = run()
    c.expect(res["outcome"] == "contrary" and res["secondary"]["paper_comparison"]["differences"],
             "US1-4 paper figures that differ -> contrary")
    mod.FIGURES = None

    real_fixture(c, mod)
    pool_fixture(c, mod)

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if a.dev_bin and has_rank(a.dev_bin):  # the full census is the run of record's job, not a test's
        print("note: this build has studio lab rank; the planted-root dry run is left to the MG-720 follow-up check")
        return c.done()
    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    with EP.EntryRoot("E11") as p:  # the registered entry on this build (dry run, never of record)
        r, res = p.run(dev_bin=a.dev_bin)
        cov = (res or {}).get("coverage", [])
        rank_now = res and res["outcome"] == "not_estimable" and {x["status"] for x in cov} == {"no_rank_command"}
        c.expect(rank_now and len(cov) == 192, f"dry run without lab rank -> not_estimable, 192 cells: "
                                               f"{r.stdout[-400:]} {r.stderr[-400:]}")
        calls = [x for x in p.attempts() if x.get("kind") == "call"]
        c.expect(len(calls) == 1 and calls[0]["args"] == ["--help"], f"the catalog is the only studio call: {calls}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
