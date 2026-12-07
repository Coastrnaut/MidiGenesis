"""E29 autonomous loop vs one-shot best-of-N at matched compute (MG-787, R6-097): registered analysis, run by
run_experiment.py.

A contrast (family C06-R1). Offline engines only: a mechanism result of the loop, never a model result. Units are the
24 R6-004 briefs (their MGL song as the plan, their sidecar as the brief targets) x the runner's 5 seeds. Every cell
gets a fresh workspace (`midigenesis_ws import`) and the arms run through `studio auto run` (R6-096):
  L  --arm loop      (default stop D: target, patience 2 at margin 0.01, 8 iterations, budget)   budget 12
  R  --arm resample  (same stop)                                                                budget 12
  G  --arm greedy    (same stop)                                                                budget 12
  S  --arm single                                                                               budget 1
  O  12 `--arm single` runs at seeds s..s+11 (the realisations best-of-N takes, in seed order)
  L24 --arm loop to the ceiling (8 iterations or 24 evaluations) for the stop-rule secondary
Each run's evaluations are read from `studio auto log` (every `check` step carries the evaluation and its checks) and
its points from `studio auto curve`. The note-level share of an evaluation is the share of its note-level checks
(`brief.key`, `chord_fit.*`) satisfied; after each evaluation the best candidate so far is chosen by the loop's
lexicographic order (more hard checks satisfied, then smaller failed distance; earlier on ties) and its share is the
best-so-far value. Anytime AUC = mean of the best-so-far share over evaluations 1-12 (a run that stops early keeps its
last value).

Primary: per brief the seed mean of AUC(L) - AUC(O); exact one-sided Wilcoxon signed-rank (sign test under the
runner's fallback), Hodges-Lehmann shift with percentile bootstrap 95% interval, MDE. Seed-sensitivity census
(research ruling 2026-12-06): k = briefs whose single-pass note-level share changes with the seed; k < 5 makes the
primary `not_estimable` ("not testable on this fixture set"). Outcome: support (p < 0.05 and shift > 0, raw; Holm runs
once in the evidence pack), contrary (shift < 0 and the 95% interval entirely below 0), null otherwise. The result
records raw p only, one per primary and one per id-carrying secondary (`secondaries`); no adjusted value (MG-709).
"""
import json
import shutil
import tempfile
from pathlib import Path

import corpus
import stats

SONGS = "tests/fixtures/r6/main/songs"
SIDECARS = "tests/fixtures/r6/main/sidecars"
SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]
BUDGET, TRACE_BUDGET, N_O = 12, 24, 12
STOP_D = {"patience": 2, "margin": 0.01, "max_iterations": 8}
STOP_TRACE = {"patience": 8, "margin": 0, "max_iterations": 8}
ARMS = ("L", "R", "G", "S")
ARM_FLAG = {"L": "loop", "R": "resample", "G": "greedy", "S": "single"}
PLAN_FIELDS = ("brief.tempo", "brief.metre", "brief.length", "brief.sections")
GUARD_IDS = ("recurrence.exact_ceiling",)
CASES, CENSUS_MIN, RERUN_EVERY, NI_MARGIN = 48, 5, 10, -0.05
DEVIATIONS = [
    "E29 method note: O (best-of-12) is realised as 12 `studio auto run --arm single` runs at seeds s..s+11 in seed "
    "order, the realisations, check and lexicographic selection of the best-of-n arm, because only single runs write "
    "each realisation's checks to the decision log; `studio auto log` is read besides `auto run` and `auto curve`.",
    "E29 deviation: the 48 failed-constraint cases (former E21) are the brief x seed cells whose single-pass "
    "realisation fails exactly one note-level check, taken from the E29 traces in frozen order, not the R6-037 "
    "scripted case set (`studio auto run` takes no located constraint); a repair round r is evaluation r + 1.",
    "E29 method note: the stop-rule iteration is one evaluation of the 24-evaluation L trace.",
    "E29 method note: the head of each run's draft branch is exported with `studio export --format mid` only to keep the song "
    "for listening (runner song rule); the export is never read by the analysis.",
    "E29 method note: the runner manifest takes no per-entry block, so the seam ids read by L/R/G are listed in "
    "objective-seam-ids.json beside result.json and in result.json `secondary.guards`.",
]


# ---------------------------------------------------------------------------------------------------- traces
def call(ctx, args):
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ((env or {}).get("error") or {}).get("code")


def summary(ev):
    """One evaluation: revision, note-level share and failed ids, objective, guards."""
    checks = ev.get("checks") or []
    note = [c for c in checks if c.get("id") == "brief.key" or str(c.get("id", "")).startswith("chord_fit.")]
    seams = ev.get("seams") or {}
    return {"revision": ev.get("revision"),
            "note_share": (sum(1 for c in note if c.get("satisfied")) / len(note)) if note else None,
            "note_failed": sorted(c["id"] for c in note if not c.get("satisfied")),
            "failed": sorted(c["id"] for c in checks if not c.get("satisfied")),
            "plan_ok": all(c.get("satisfied") for c in checks if c.get("id") in PLAN_FIELDS),
            "objective": (ev.get("satisfied_hard", 0), -float(ev.get("failed_distance") or 0.0)),
            "guard_flagged": bool(ev.get("guard_flagged")),
            "seam_ids": sorted(c["id"] for c in checks if str(c.get("id", "")).startswith("seam.")),
            "seams": {(k if k.startswith("seam.") else "seam." + k): v for k, v in seams.items()
                      if isinstance(v, (int, float))}}


def run_arm(ctx, ws, plan, brief, arm, seed, budget, stop, key):
    """{"status": "ok", "evals", "faults", "outcome"} or {"status": "excluded"|"refused: code"}."""
    args = ["auto", "run", "--project", str(ws), "--provider", "offline", "--plan", str(plan), "--brief", str(brief),
            "--budget", json.dumps({"evaluations": budget}), "--arm", ARM_FLAG[arm], "--seed", str(seed)]
    if arm != "S":
        args += ["--stop", json.dumps(stop)]
    code, env, err = call(ctx, args)
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(key, "timeout" if code is None else f"crash exit {code}")
        return {"status": "excluded"}
    if code != 0:
        return {"status": f"refused: {err}"}
    n = str(env["result"]["run"])
    code, log, err = call(ctx, ["auto", "log", "--project", str(ws), "--run", n])
    if code != 0 or not log:
        ctx.exclude(key + "|log", f"auto log exit {code}")
        return {"status": "excluded"}
    steps = [r.get("step") or {} for r in (log.get("result") or {}).get("records") or []]
    evals = [summary(s["evaluation"]) for s in steps if s.get("kind") == "check" and s.get("evaluation")]
    faults = {}
    for s in steps:
        c = (s.get("fault") or {}).get("code") if s.get("kind") == "locate" else None
        if c:
            faults[c] = faults.get(c, 0) + 1
    keep_song(ctx, ws, env["result"].get("branch"), arm, key, seed)
    code, curve, _ = call(ctx, ["auto", "curve", "--project", str(ws), "--run", n])
    points = len(((curve or {}).get("result") or {}).get("points") or []) if code == 0 else None
    return {"status": "ok", "evals": evals, "faults": faults, "outcome": env["result"].get("outcome"),
            "curve_points": points}


def keep_song(ctx, ws, branch, arm, key, seed):
    """Export the head of the run's draft branch as MIDI and keep it under songs/<arm>/ (listening only; FR-009)."""
    if not branch:
        return
    out = Path(str(ws) + "-export")
    out.mkdir(parents=True, exist_ok=True)
    code, env, _ = call(ctx, ["export", "--project", str(ws), "--branch", str(branch), "--format", "mid",
                              "--out", str(out), "--overwrite"])
    mids = sorted(out.glob("*.mid")) if code == 0 and out.is_dir() else []
    if mids:
        parts = key.split("|")  # brief|seed|arm|tag, or a recorded-plan id
        unit, tag = (parts[0], parts[3]) if len(parts) == 4 else (key, "recorded")
        ctx.keep_song(mids[0], arm if tag == "main" else f"{arm}-{tag}", unit, seed,
                      command=f"studio auto run --arm {ARM_FLAG[arm]}; studio export --branch {branch}")
    else:
        ctx.exclude(key + "|song", f"export exit {code}")


def best_trace(evals, n):
    """Best-so-far note-level share after each of evaluations 1..n by the loop's lexicographic order."""
    out, best = [], None
    for e in evals[:n]:
        if best is None or e["objective"] > best["objective"]:
            best = e
        out.append(best)
    while out and len(out) < n:
        out.append(out[-1])
    return out


def share(e):
    return e["note_share"] if e and e["note_share"] is not None else 0.0


def auc(evals, n=BUDGET):
    t = best_trace(evals, n)
    return stats.mean([share(e) for e in t]) if t else None


def first_full(evals, n=BUDGET):
    for i, e in enumerate(best_trace(evals, n)):
        if share(e) == 1.0:
            return i + 1
    return None


# ---------------------------------------------------------------------------------------------------- analysis parts
def paired(d, ctx):
    if ctx.fallback_active:
        t = stats.sign_test(d)
        method = "sign_test"
    else:
        t = stats.wilcoxon_signed_rank(d)
        method = "wilcoxon_signed_rank_exact"
    hl = stats.hodges_lehmann(d)
    return {"estimate": hl["estimate"], "interval": hl["interval"], "method": method,
            "interval_method": "percentile_bootstrap_ci", "p_raw": t["p_greater"],
            "n_units": len(d)}


def brief_means(cells, arm, value):
    out = {}
    for c in cells:
        tr = c["arms"].get(arm)
        if tr and tr["status"] == "ok":
            v = value(tr)
            if v is not None:
                out.setdefault(c["brief"], []).append(v)
    return {b: stats.mean(v) for b, v in out.items()}


def contrast(cells, a, b, ctx, value):
    ma, mb = brief_means(cells, a, value), brief_means(cells, b, value)
    ids = sorted(set(ma) & set(mb))
    return ids, [ma[i] - mb[i] for i in ids]


def raw_table(ctx, cells):
    """C13: E39's raw table of the primary: per brief and seed, AUC(L) minus AUC(O); a seed where either arm did not
    run is a technical failure, an undefined AUC is null (stats.raw_arm_rows, as brief_means)."""
    rows = []
    for brief in dict.fromkeys(c["brief"] for c in cells):
        mine = [c for c in cells if c["brief"] == brief]
        a, b = ({c["seed"]: auc(c["arms"][x]["evals"]) for c in mine if (c["arms"].get(x) or {}).get("status") == "ok"}
                for x in ("L", "O"))
        rows += stats.raw_arm_rows(brief, "O", [c["seed"] for c in mine], a, b)
    stats.write_raw_table(ctx.out_dir, rows, "O")


def stop_index(trace, rule):
    """Evaluation (1-based) at which `rule` stops the best-so-far trace."""
    vals = [share(e) for e in trace]
    n = len(vals)
    if rule[0] == "fixed":
        return min(rule[1], n)
    if rule[0] == "oracle":
        return vals.index(max(vals)) + 1
    p, m, cap = (rule[1], rule[2], n) if rule[0] == "patience" else (2, 0.01, min(8, n))
    for t in range(1, n + 1):
        if rule[0] == "D" and vals[t - 1] == 1.0:
            return t
        if t > p and vals[t - 1] - vals[t - 1 - p] <= m:
            return t
        if t >= cap:
            return t
    return n


RULES = ([("fixed", k) for k in (1, 2, 3, 4, 8)] + [("patience", p, m) for p in (1, 2, 3) for m in (0.0, 0.01)] +
         [("D",), ("oracle",)])


def stop_table(cells, ctx):
    rows, per_rule = [], {}
    for c in cells:
        tr = c["arms"].get("L24")
        if not tr or tr["status"] != "ok" or not tr["evals"]:
            continue
        trace = best_trace(tr["evals"], len(tr["evals"]))
        oracle = max(share(e) for e in trace)
        for r in RULES:
            i = stop_index(trace, r)
            per_rule.setdefault(r, []).append((share(trace[i - 1]), i, oracle - share(trace[i - 1])))
    for r, v in per_rule.items():
        rows.append({"rule": "-".join(str(x) for x in r), "cells": len(v), "mean_satisfaction": stats.mean([x[0] for x in v]),
                     "mean_evaluations": stats.mean([x[1] for x in v]), "mean_regret": stats.mean([x[2] for x in v])})
    d = [a[0] - b[0] for a, b in zip(per_rule.get(("D",), []), per_rule.get(("fixed", 8), []))]
    ni = stats.percentile_bootstrap_ci(d, level=0.90, effect="D_minus_fixed8") if d else None
    first_late = sum(1 for c in cells if c["arms"].get("L24", {}).get("status") == "ok" and
                     (first_full(c["arms"]["L24"]["evals"], TRACE_BUDGET) or 0) > 3)
    return {"rows": rows, "d_minus_fixed8": {"n": len(d), "estimate": stats.mean(d) if d else None,
                                             "lower_bound_95_one_sided": ni["interval"][0] if ni else None,
                                             "margin": NI_MARGIN,
                                             "non_inferior": bool(ni and ni["interval"][0] > NI_MARGIN)},
            "first_full_after_iteration_3": first_late}


def rerun_census(ctx, cells, run_cell):
    picked = cells[::RERUN_EVERY] or cells[:1]
    reproduced, rows = 0, []
    for c in picked:
        tr = c["arms"].get("L24")
        again = run_cell(c, "L", TRACE_BUDGET, STOP_D, "rerun")
        ok = bool(tr and tr["status"] == "ok" and again["status"] == "ok" and again["evals"] and
                  [e["revision"] for e in again["evals"]] == [e["revision"] for e in tr["evals"][:len(again["evals"])]])
        reproduced += ok
        rows.append({"brief": c["brief"], "seed": c["seed"], "reproduced": ok})
    return {"cells": len(picked), "reproduced": reproduced, "rows": rows}


def restored_by(evals, check, initial_failed, r):
    t = best_trace(evals, r + 1)
    if not t:
        return False
    e = t[-1]
    return check not in e["failed"] and set(e["failed"]) <= set(initial_failed) - {check}


def failed_constraint_cases(cells):
    cases = []
    for c in cells:
        s, lt, rt = c["arms"].get("S"), c["arms"].get("L"), c["arms"].get("R")
        if not (s and s["status"] == "ok" and s["evals"] and lt and rt and lt["status"] == "ok" and rt["status"] == "ok"):
            continue
        first = s["evals"][0]
        if len(first["note_failed"]) != 1:
            continue
        chk = first["note_failed"][0]
        same = [e["revision"] for e in lt["evals"]] == [e["revision"] for e in rt["evals"]]
        row = {"brief": c["brief"], "seed": c["seed"], "check": chk,
               "label": "by_construction" if same else "contrast",
               "l_rounds": [restored_by(lt["evals"], chk, first["failed"], r) for r in (1, 2, 3, 4)],
               "r_rounds": [restored_by(rt["evals"], chk, first["failed"], r) for r in (1, 2, 3, 4)]}
        cases.append(row)
        if len(cases) == CASES:
            break
    live = [x for x in cases if x["label"] == "contrast"]
    b = sum(1 for x in live if x["l_rounds"][1] and not x["r_rounds"][1])
    cc = sum(1 for x in live if x["r_rounds"][1] and not x["l_rounds"][1])
    per_round = {arm: [sum(1 for x in cases if x[f"{arm}_rounds"][r]) for r in range(4)] for arm in ("l", "r")}
    return {"cases": cases, "n": len(cases), "by_construction": len(cases) - len(live), "requested": CASES,
            "mcnemar": {"b_l_only": b, "c_r_only": cc}, "mcnemar_p_raw": stats.mcnemar_exact(b, cc, "greater"),
            "restored_per_round": per_round}


def guards(cells):
    objective = sorted({i for c in cells for a in ("L", "R", "G") if c["arms"].get(a, {}).get("status") == "ok"
                        for e in c["arms"][a]["evals"] for i in e["seam_ids"]})
    seen = sorted({k for c in cells for t in c["arms"].values() if t.get("status") == "ok"
                   for e in t["evals"] for k in e["seams"]})
    guard_ids = [g for g in list(GUARD_IDS) + seen if g not in objective]
    per_arm = {}
    for a in ("L", "R", "G", "S", "O"):
        finals = [best_trace(c["arms"][a]["evals"], BUDGET)[-1] for c in cells
                  if c["arms"].get(a, {}).get("status") == "ok" and c["arms"][a]["evals"]]
        per_arm[a] = {"cells": len(finals), "recurrence_flagged": sum(1 for e in finals if e["guard_flagged"]),
                      "seams": {g: stats.mean([e["seams"][g] for e in finals if g in e["seams"]])
                                for g in guard_ids if any(g in e["seams"] for e in finals)}}
    return {"objective_seam_ids": objective, "guard_ids": guard_ids, "per_arm": per_arm}


def recorded_stratum(ctx, tmp):
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        return {"outcome": "not_estimable", "reason": f"recorded sources absent from this checkout ({len(missing)}); "
                                                      "no cell is synthesised"}
    records = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    attrs = {a["id"]: a for a in json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]}
    rows, excluded = [], []
    for r in records:
        row = {"id": r["id"], "provider": r["provider"], "label": r["label"], "status": "not_accepted"}
        if r["reason"] == "mgl_sha256_mismatch":
            ctx.exclude(r["id"], "plan file sha256 differs from its cell")
            excluded.append(r["id"])
            row["status"] = "excluded"
        elif r["grade"] == "bindable":
            brief = tmp / f"rec-{r['id']}.json"
            brief.write_text(json.dumps(corpus.brief_targets(attrs[r["prompt"]])), encoding="utf-8")
            ws = tmp / f"rec-ws-{len(rows)}"
            code, _ = ctx.workspace_import("release", ctx.root / r["plan_file"], ws, int(r["seed"]))
            if code != 0:
                row["status"] = "excluded"
            else:
                lt = run_arm(ctx, ws, ctx.root / r["plan_file"], brief, "L", int(r["seed"]), BUDGET, STOP_D, r["id"])
                singles = [run_arm(ctx, ws, ctx.root / r["plan_file"], brief, "S", int(r["seed"]) + i, 1, None, r["id"])
                      for i in range(N_O)]
                oev = [o["evals"][0] for o in singles if o["status"] == "ok" and o["evals"]]
                row.update(status="accepted", auc_l=auc(lt["evals"]) if lt["status"] == "ok" else None,
                           auc_o=auc(oev) if oev else None)
        rows.append(row)
    by = {}
    for x in rows:
        by.setdefault(f"{x['provider']}|{x['label']}", []).append(x)
    out = {}
    for k, xs in by.items():
        acc = [x for x in xs if x["status"] == "accepted" and x.get("auc_l") is not None]
        out[k] = {"itt_cells": len(xs), "per_protocol_cells": len(acc),
                  "mean_auc_l": stats.mean([x["auc_l"] for x in acc]) if acc else None,
                  "mean_auc_o": stats.mean([x["auc_o"] for x in acc if x["auc_o"] is not None]) if acc else None}
    return {"outcome": "descriptive", "groups": out, "excluded": excluded,
            "note": "mechanism result on recorded LLM-written plans; every later step offline; never a model result"}


# ---------------------------------------------------------------------------------------------------- entry point
def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    tmp = Path(tempfile.mkdtemp(prefix="e29-"))
    cells = []
    try:
        def run_cell(c, arm, budget, stop, tag):
            ws = tmp / f"ws-{c['brief']}-{c['seed']}-{arm}-{tag}"
            code, env = ctx.workspace_import("release", c["plan"], ws, c["seed"])
            if code != 0:
                return {"status": "excluded" if code is None or code == 1 else f"refused: import exit {code}"}
            return run_arm(ctx, ws, c["plan"], c["brief_file"], arm, c["seed"], budget, stop,
                           f"{c['brief']}|{c['seed']}|{arm}|{tag}")

        for b in SONG_IDS:
            for s in ctx.seeds:
                c = {"brief": b, "seed": int(s), "plan": ctx.root / SONGS / f"{b}.mgl",
                     "brief_file": ctx.root / SIDECARS / f"{b}.targets.json", "arms": {}}
                for arm in ARMS:
                    c["arms"][arm] = run_cell(c, arm, 1 if arm == "S" else BUDGET, STOP_D, "main")
                if c["arms"]["L"]["status"] == "refused: studio.usage.unknown_command":
                    return {"outcome": "not_estimable", "reason": "the build has no `studio auto run` "
                            f"({c['arms']['L']['status']})", "coverage": [{"brief": b, "seed": s, "status": "no_command"}]}
                c["arms"]["O"] = singles_trace(c, run_cell)
                c["arms"]["L24"] = run_cell(c, "L", TRACE_BUDGET, STOP_TRACE, "trace")
                cells.append(c)
        census = rerun_census(ctx, cells, run_cell)
        recorded = recorded_stratum(ctx, tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return finish(ctx, cells, census, recorded)


def singles_trace(c, run_cell):
    """O: the 12 single-pass realisations at seeds s..s+11 as one trace (realisation i = evaluation i + 1)."""
    evals, bad = [], None
    for i in range(N_O):
        o = c["arms"]["S"] if i == 0 else run_cell(dict(c, seed=c["seed"] + i), "S", 1, None, f"o{i}")
        if o["status"] != "ok" or not o["evals"]:
            bad = o["status"]
            break
        evals.append(o["evals"][0])
    if bad:
        return {"status": bad}
    return {"status": "ok", "evals": evals, "faults": {}, "outcome": "best_of_12"}


def finish(ctx, cells, census, recorded):
    rows = [{"brief": c["brief"], "seed": c["seed"], "arm": a, "status": t["status"],
             "outcome": t.get("outcome"), "evaluations": len(t.get("evals") or []), "faults": t.get("faults"),
             "evals": [{k: e[k] for k in ("revision", "note_share", "failed", "guard_flagged")} for e in t.get("evals") or []]}
            for c in cells for a, t in c["arms"].items()]
    (ctx.out_dir / "traces.jsonl").write_text("".join(json.dumps(r, sort_keys=True) + "\n" for r in rows),
                                              encoding="utf-8")
    curves = {a: [stats.mean([share(best_trace(c["arms"][a]["evals"], BUDGET)[t]) for c in cells
                              if c["arms"].get(a, {}).get("status") == "ok" and c["arms"][a]["evals"]] or [0.0])
                  for t in range(BUDGET)] for a in ("L", "O", "R", "G", "S")}
    (ctx.out_dir / "anytime-curves.json").write_text(json.dumps(curves, indent=1, sort_keys=True), encoding="utf-8")
    stops = stop_table(cells, ctx)
    stops["rerun_census"] = census
    (ctx.out_dir / "stop-rules.json").write_text(json.dumps(stops, indent=1, sort_keys=True), encoding="utf-8")
    g = guards(cells)
    (ctx.out_dir / "objective-seam-ids.json").write_text(json.dumps({"objective_seam_ids": g["objective_seam_ids"],
                                                                     "guard_ids": g["guard_ids"]}, indent=1),
                                                         encoding="utf-8")
    fc = failed_constraint_cases(cells)
    (ctx.out_dir / "repair-vs-resample.json").write_text(json.dumps(fc, indent=1, sort_keys=True), encoding="utf-8")
    coverage = [{"brief": r["brief"], "seed": r["seed"], "arm": r["arm"], "status": r["status"]} for r in rows]

    # census k: briefs whose single-pass note-level share changes with the seed (O realisations, every seed)
    values = {}
    for c in cells:
        if c["arms"].get("O", {}).get("status") == "ok":
            values.setdefault(c["brief"], set()).update(share(e) for e in c["arms"]["O"]["evals"])
    k = sum(1 for v in values.values() if len(v) > 1)

    ids, d = contrast(cells, "L", "O", ctx, lambda t: auc(t["evals"]))
    raw_table(ctx, cells)
    secondary = {
        "census_k": k,
        "end_of_budget_full": {a: stats.mean([1.0 if share(best_trace(c["arms"][a]["evals"], BUDGET)[-1]) == 1.0 else 0.0
                                              for c in cells if c["arms"].get(a, {}).get("status") == "ok"
                                              and c["arms"][a]["evals"]] or [0.0]) for a in ("L", "O", "R", "G", "S")},
        "evaluations_to_first_full": {a: stats.mean([x for x in (first_full(c["arms"][a]["evals"]) for c in cells
                                                                   if c["arms"].get(a, {}).get("status") == "ok") if x]
                                                      or [0.0]) for a in ("L", "O", "R", "G")},
        "guards": g,
        "faults": {a: sum_faults(cells, a) for a in ("L", "R", "G")},
        "plan_level_by_construction": {a: {"cells": n, "plan_fields_met_at_first": m}
                                       for a, (n, m) in plan_level(cells).items()},
        "stop_rules": {"rows": len(stops["rows"]), "d_minus_fixed8": stops["d_minus_fixed8"],
                       "rerun_reproduced": f"{census['reproduced']}/{census['cells']}"},
        "repair_vs_resample": {k2: fc[k2] for k2 in ("n", "by_construction", "mcnemar", "restored_per_round")},
        "recorded_plan_stratum": recorded}
    cons = []
    for other in ("R", "G", "S"):
        i2, d2 = contrast(cells, "L", other, ctx, lambda t: auc(t["evals"]))
        cons.append({"id": f"L-{other}", **(paired(d2, ctx) if d2 else {"p_raw": None, "n_units": 0})})
    # raw p of each secondary under its id (the runner refuses adjusted values; Holm within the entry runs in R6-090)
    secondaries = cons + [{"id": "repair_vs_resample.mcnemar", "method": "exact_mcnemar",
                           "b_l_only": fc["mcnemar"]["b_l_only"], "c_r_only": fc["mcnemar"]["c_r_only"],
                           "p_raw": fc["mcnemar_p_raw"]}]
    if not d or len(ids) < len(SONG_IDS):
        return {"outcome": "not_estimable", "reason": f"incomplete: {len(ids)} of {len(SONG_IDS)} briefs observed in "
                f"both L and O", "coverage": coverage, "secondary": secondary,
                "secondaries": secondaries}
    p = paired(d, ctx)
    mde = stats.mde(lambda e: stats.power_wilcoxon(len(d), e)["power"], hi=5.0)
    primary = dict(p, metric="brief-level anytime AUC of the best-so-far note-level share over evaluations 1-12, "
                              "L minus O (seed mean)", census_k=k, mde=mde,
                   mde_note=None if mde is not None else f"power 0.8 not reached for d <= 5 at n = {len(d)}")
    if k < CENSUS_MIN:
        return {"outcome": "not_estimable", "reason": f"not testable on this fixture set: seed-sensitivity census "
                f"k = {k} < {CENSUS_MIN}", "primary": primary, "secondary": secondary,
                "secondaries": secondaries, "coverage": coverage}
    if p["p_raw"] < 0.05 and p["estimate"] > 0:
        outcome = "support"
    elif p["estimate"] < 0 and p["interval"] and p["interval"][1] < 0:
        outcome = "contrary"
    else:
        outcome = "null"
    return {"outcome": outcome, "primary": primary, "secondary": secondary,
                "secondaries": secondaries, "coverage": coverage}


def sum_faults(cells, arm):
    out = {}
    for c in cells:
        for code, n in (c["arms"].get(arm, {}).get("faults") or {}).items():
            out[code] = out.get(code, 0) + n
    return out


def plan_level(cells):
    out = {}
    for c in cells:
        for a in ("L", "O", "S"):
            t = c["arms"].get(a)
            if t and t["status"] == "ok" and t["evals"]:
                n, m = out.get(a, (0, 0))
                out[a] = (n + 1, m + (1 if t["evals"][0]["plan_ok"] else 0))
    return out
