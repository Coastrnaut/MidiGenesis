"""E11 X7b selection comparison and missingness audit (MG-782, R6-052): registered analysis, run by run_experiment.py.

A census of a frozen set: 48 candidate pools (the 24 R6-004 main songs x seed blocks a and b of 32 engine seeds from the
20261203 family) ranked by the four rankers of `midigenesis_ws studio lab rank` (MG-720): pareto, composite, chebyshev
and sweep. Per ranker the adherence pass value (R6-007) of its top pick; per pool whether the top picks differ in pass
value, the share of missing objective values, Kendall tau-b of each objective pair, the conflict diagnostic (a negative
tau) and the composite's top 3 that are non-dominated beside the random-ranking expectation (RT-C13-1). Counts,
proportions and point values only: no test, no interval, no p.

Outcome (spec FR-005): not_estimable when a pool x ranker cell is not observed (no `lab rank` in the catalog, an
excluded technical failure, a missing ranking), with one coverage row per cell; contrary when research's stated paper
figures (optional paper_figures.py beside this file) differ from the census; support otherwise. E11 has no null rule.
The pool folder format and the ranking fields are an adapter checked on the frozen build (a difference is a deviation).
Chore C21 (fields as `studio lab rank` prints them, src/evolution/lab_commands.cpp and src/analysis/ranking.cpp): the
candidates are `ranking.order` (an object, not a list); each carries a `values` array in the order of the top-level
`objectives` [{metric, sense, weight}]; there is no per-candidate pass, so the top pick's pass is the plan-level
adherence value; the values are already oriented by `sense` (less = 1 - x, target = closeness), so larger is better for
every sense and the non-dominated set compares them as printed.
"""
import json
import math
from itertools import combinations

import stats

RANKERS = ("pareto", "composite", "chebyshev", "sweep")
SONGS = [f"main-{n:02d}" for n in range(1, 25)]
BLOCKS = {"a": 1, "b": 33}  # first seed offset of each block of 32
POOL_SIZE = 32
SEED_BASE = 20261203

try:  # the paper's stated figures, when research provides them: {"discordant_pools": n, "top_pass": {ranker: rate}}
    from paper_figures import FIGURES
except ImportError:
    FIGURES = None


def pools():
    """The 48 frozen pools: id, song, seeds."""
    return [{"id": f"{song}-{b}", "song": song, "seeds": [SEED_BASE + off + i for i in range(POOL_SIZE)]}
            for song in SONGS for b, off in BLOCKS.items()]


def discover(catalog):
    """The catalogued `lab rank` command, or None."""
    for cmd in (catalog or {}).get("result", {}).get("commands", []):
        if cmd.get("id") == "lab rank":
            return cmd
    return None


def tau(xs, ys):
    """Kendall tau-b (stats.kendall_tau_b) over the pairs where both values are present; None when undefined."""
    pts = [(x, y) for x, y in zip(xs, ys) if x is not None and y is not None]
    t = stats.kendall_tau_b([p[0] for p in pts], [p[1] for p in pts])
    return None if math.isnan(t) else round(t, 6)


SENSE_DIRECTION = {"more": "max", "less": "max", "target": "max"}  # values printed oriented: larger is better


def required(obj, name, where):
    """Chore C29: a key `studio lab rank` always prints (src/evolution/lab_commands.cpp: objectives at 470,
    missing_objectives at 473; src/analysis/ranking.cpp selectionJson: each candidate's values at 568). A missing one is
    a runner failure (the analysis raises, run_experiment records not_run), never a default; an empty list is reported
    as it is."""
    if not isinstance(obj, dict) or name not in obj:
        raise KeyError(f"studio lab rank output for {where} has no {name}")
    return obj[name]


def objectives_of(res, where="the ranking"):
    """[(metric, direction)] in the order of each candidate's `values`; an unknown sense is refused (KeyError)."""
    return [(o["metric"], SENSE_DIRECTION[o["sense"]]) for o in required(res, "objectives", where)]


def non_dominated(cands, names, directions):
    """Candidate ids no other candidate dominates (all objectives present; direction max unless stated min)."""
    def vec(c):
        return [c["objectives"][n] * (-1 if directions.get(n) == "min" else 1) for n in names]
    full = [c for c in cands if all(c.get("objectives", {}).get(n) is not None for n in names)]
    out = set()
    for c in full:
        v = vec(c)
        if not any(all(a >= b for a, b in zip(vec(o), v)) and vec(o) != v for o in full if o is not c):
            out.add(c["id"])
    return out


def cand_id(c):
    return str(c.get("candidate", c.get("seed", c.get("id"))))


def rank_cell(ctx, pool, ranker, pool_dir):
    """(status, ranking result or None) of one pool x ranker cell."""
    code, env = ctx.studio("release", "midigenesis_ws", ["lab", "rank", "--pool", str(pool_dir), "--ranker", ranker])
    if code is None or (env is None and code not in (0,)):
        ctx.exclude(f"{pool['id']}|{ranker}", "timeout" if code is None else f"crash exit {code}")
        return ("excluded:timeout" if code is None else f"excluded:exit {code}"), None
    res = (env or {}).get("result") or {}
    order = (res.get("ranking") or {}).get("order") if isinstance(res.get("ranking"), dict) else None
    if code != 0 or not isinstance(order, list) or not order:
        return "missing_output", None
    return "observed", res


def pool_pass(ctx, pool):
    """The plan-level adherence pass value of the pool's song (R6-007), or None when not observed."""
    songs, side = ctx.root / "tests/fixtures/r6/main/songs", ctx.root / "tests/fixtures/r6/main/sidecars"
    song = songs / f"{pool['song']}.mgl"
    code, env = ctx.studio("release", "midigenesis_ws", ["adherence", "--plan", str(song), "--brief",
                                                         str(side / f"{pool['song']}.targets.json"), "--input", str(song)])
    if code is None or env is None:
        ctx.exclude(f"{pool['id']}|adherence", "timeout" if code is None else f"crash exit {code}")
        return None
    return (env.get("result") or {}).get("outcome") == "pass"


def census_pool(pool, cells, plan_pass):
    """Per-pool figures from the observed rankings of its four cells."""
    tops, missing, objective_names, directions, cands = {}, 0, [], {}, []
    for ranker, res in cells.items():
        tops[ranker] = plan_pass  # no per-candidate pass is printed: the plan-level adherence value (R6-007)
        if ranker == "composite":
            objs = objectives_of(res, f"{pool['id']}|{ranker}")
            directions = dict(objs)
            objective_names = [n for n, _ in objs]
            cands = [dict(c, id=cand_id(c), objectives=dict(zip(objective_names,
                                                               required(c, "values", f"{pool['id']}|{ranker}"))))
                     for c in res["ranking"]["order"]]
            missing = sum(1 for c in cands for n in objective_names if c["objectives"].get(n) is None)
    slots = len(cands) * len(objective_names)
    taus = {f"{a}~{b}": tau([c["objectives"].get(a) for c in cands], [c["objectives"].get(b) for c in cands])
            for a, b in combinations(objective_names, 2)}
    nd = non_dominated(cands, objective_names, directions) if objective_names else set()
    passes = {v for v in tops.values() if v is not None}
    return {"pool": pool["id"], "top_pass": tops, "discordant": len(passes) > 1,
            "missingness": round(missing / slots, 6) if slots else None, "kendall": taus,
            "conflict": any(t is not None and t < 0 for t in taus.values()),
            "composite_top3_nondominated": sum(1 for c in cands[:3] if c["id"] in nd),
            "random_expected": round(3 * len(nd) / len(cands), 6) if cands else None}


def analyze(ctx):
    plan = pools()
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    if discover(catalog) is None:
        ctx.check("lab_rank", "missing", "no studio lab rank in this build (MG-720)")
        return {"outcome": "not_estimable", "reason": "no `studio lab rank` command in this build (MG-720): no ranking",
                "coverage": [{"pool": p["id"], "ranker": r, "status": "no_rank_command"} for p in plan for r in RANKERS]}
    coverage, rows = [], []
    for pool in plan:
        pool_dir = ctx.out_dir / "pools" / pool["id"]
        pool_dir.mkdir(parents=True, exist_ok=True)
        song = (ctx.root / "tests/fixtures/r6/main/songs" / f"{pool['song']}.mgl").as_posix()
        (pool_dir / "pool.json").write_text(json.dumps({"plan": song, "seeds": pool["seeds"]}, indent=1), encoding="utf-8")
        plan_pass = pool_pass(ctx, pool)
        cells = {}
        for ranker in RANKERS:
            status, res = rank_cell(ctx, pool, ranker, pool_dir)
            coverage.append({"pool": pool["id"], "ranker": ranker, "status": status,
                             "missing_objectives": 0 if res is None else len(
                                 required(res, "missing_objectives", f"{pool['id']}|{ranker}"))})
            if res is not None:
                cells[ranker] = res
        if len(cells) == len(RANKERS):
            rows.append(census_pool(pool, cells, plan_pass))
    if any(c["status"] != "observed" for c in coverage):
        bad = sum(c["status"] != "observed" for c in coverage)
        return {"outcome": "not_estimable", "reason": f"incomplete census: {bad} of {len(coverage)} pool x ranker cells "
                "not observed", "coverage": coverage}
    n = len(rows)
    by_ranker = {r: {"top_pass": sum(1 for x in rows if x["top_pass"][r]),
                     "observed": sum(1 for x in rows if x["top_pass"][r] is not None), "pools": n} for r in RANKERS}
    for v in by_ranker.values():
        v["rate"] = round(v["top_pass"] / v["observed"], 6) if v["observed"] else None
    discordant = sum(x["discordant"] for x in rows)
    figures = {"discordant_pools": discordant, "top_pass": {r: by_ranker[r]["rate"] for r in RANKERS}}
    diffs = [] if FIGURES is None else [{"figure": k, "paper": v, "census": figures.get(k)}
                                        for k, v in sorted(FIGURES.items()) if figures.get(k) != v]
    res = {"outcome": "contrary" if diffs else "support",
           "primary": {"metric": "top-pick adherence pass rate per ranker; pools whose top picks differ in pass value",
                       "estimate": round(discordant / n, 6) if n else 0.0, "discordant_pools": discordant,
                       "n_pools": n, "by_ranker": by_ranker,
                       "mde": "not_applicable: census of a frozen set (no interval, no p)"},
           "secondary": {"by_pool": rows, "conflict_pools": sum(x["conflict"] for x in rows),
                         "composite_top3_nondominated": {
                             "observed": sum(x["composite_top3_nondominated"] for x in rows),
                             "random_expected": round(sum(x["random_expected"] or 0 for x in rows), 6)},
                         "paper_comparison": {"made": FIGURES is not None, "differences": diffs}},
           "coverage": coverage}
    if diffs:
        res["reason"] = "paper figures differ from the census"
    return res
