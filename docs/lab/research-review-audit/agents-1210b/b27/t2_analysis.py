"""T2 analysis: role answer length (400 vs 1500) and role turns (4 vs 8). MIDI lane exploratory, not evidence.

Pre-specified in midi-lane-studies-protocol.md section 3 with amendments A4-A8, and rulings-2026-12-10.md section 34
(G2, G4, G5, T2-1..T2-7) and section 35 with its updates. Table shells from agents-1210b/b4 Part 2.

Usage:  python -I t2_analysis.py --root <T2 folder> --order <t2-order.txt> --md out.md --json out.json

Per order row the song folder is <brief>_s<seed>_t<tokens>_k<turns>, with attempt n >= 2 in "<folder>-a<n>".
The row's outcome is its last attempt that reached the model (input + output tokens > 0; G2, T2-7).
"""
import argparse
import hashlib
import json
import math
import os
import random

CELLS = [(400, 4), (400, 8), (1500, 4), (1500, 8)]
FAIL_CODES = ("response.tool_input", "response.truncated", "tool.loop_limit", "budget.tokens")
SESSION_TOKENS = 32768  # A4-b / A5: every T2 song
BILLING = ("credit balance is too low", "reached your specified api usage limits")
SEED, RESAMPLES = 20261209, 10000  # T2-6
PLAN_SENDS = 2  # the plan request plus at most one repair (kMaxLlmPlanRepairTurns = 1)
LABEL = "MIDI lane exploratory study T2 on unfrozen build 8555d5e46; not evidence"
# Rulings section 41: request limits a role carries with a full session, read from the source at 8555d5e46.
# Every role request reaches askProvider, which sets min(literal, max(maxOutputTokens, roleMaxTokens)) (role.cpp:346).
MAX_OUTPUT_TOKENS = 1024  # ProviderBudget::maxOutputTokens default (include/midigenesis/orchestration/role.h:47)
ROLE_LITERALS = [  # (role request, source line, literal)
    ("lead composer: ctx.budget.maxOutputTokens", "src/orchestration/lead_composer.cpp:542", 1024),
    ("independent critic: criticDiffRequest(..., 800)", "src/orchestration/independent_critic.cpp:189", 800),
    ("melody hooks: roleRequestMaxTokens(budget, 600)", "src/orchestration/melody_specialist.cpp:221", 600),
    ("specialist commentary: roleRequestMaxTokens(budget, 400)", "src/orchestration/specialist_util.cpp:144", 400),
    ("theorist: roleRequestMaxTokens(budget, 400)", "src/orchestration/theorist.cpp:443", 400),
]  # roleRequestMaxTokens (role.h:66-69) returns roleMaxTokens when above the literal, else the literal.


def full_session_values(role_cap, run_max, plan_limit):
    """Section 41: the plan limit, the cell's role cap, the run's max_tokens and each literal through role.cpp:346."""
    vals = {role_cap, run_max} | ({plan_limit} if plan_limit is not None else set())
    return vals | {min(lit, max(MAX_OUTPUT_TOKENS, role_cap)) for _, _, lit in ROLE_LITERALS}


def read_order(path):
    rows = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if line and not line.startswith("#"):
                pos, block, brief, seed, t, k = line.split("|")
                rows.append({"pos": int(pos), "block": int(block), "brief": brief, "seed": int(seed),
                             "t": int(t), "k": int(k), "folder": f"{brief}_s{seed}_t{t}_k{k}"})
    return rows


def read_json(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def read_wire(path):
    lines = []
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            for line in f:
                if line.strip():
                    lines.append(json.loads(line))
    return lines


def tokens_of(res):
    t = res.get("wire_log_totals", {})
    return t.get("input_tokens", 0) + t.get("output_tokens", 0)


def attempts(root, folder):
    """Existing attempt folders of a row, as (number, name, result or None, wire lines)."""
    out = []
    for n in range(1, 10):
        name = folder if n == 1 else f"{folder}-a{n}"
        d = os.path.join(root, name)
        if os.path.isdir(d):
            res_path = os.path.join(d, "result.json")
            res = read_json(res_path) if os.path.exists(res_path) else None
            out.append((n, name, res, read_wire(os.path.join(d, "wire.jsonl"))))
    return out


def booked_not_billed(wire):
    """Worst case of dispatches that were refused before any token (booked, not billed; section 31(c))."""
    results = {w["id"]: w for w in wire if w.get("event") == "result"}
    total = 0.0
    for w in wire:
        r = results.get(w.get("id")) if w.get("event") == "dispatch" else None
        if r is not None and r.get("charged_usd", 0) == 0 and r.get("input_tokens", 0) + r.get("output_tokens", 0) == 0:
            total += w.get("worst_usd", 0.0)
    return total


def reduced_caps(wire, role_cap, run_max):
    """Sections 35 and 41: dispatch lines with max_tokens below the role cap and not a full-session value, excluding the
    plan call (the leading dispatches at the first dispatch's limit, at most PLAN_SENDS).
    Returns (reduced values, below-cap values that are full-session values)."""
    sends = [w for w in wire if w.get("event") == "dispatch"]
    skip = 0
    while skip < min(PLAN_SENDS, len(sends)) and sends[skip].get("max_tokens") == sends[0].get("max_tokens"):
        skip += 1
    full = full_session_values(role_cap, run_max, sends[0].get("max_tokens") if sends else None)
    below = [w["max_tokens"] for w in sends[skip:] if w.get("max_tokens", role_cap) < role_cap]
    return [v for v in below if v not in full], [v for v in below if v in full]


def song(row, res, wire):
    """Per-song measures from the final attempt (section 35 field map)."""
    g = res.get("generation", {})
    loops = g.get("tool_loops", 0)
    codes = [e.rsplit(": ", 1)[-1].strip() for e in g.get("tool_loop_failures", [])]
    by_code = {c: codes.count(c) for c in FAIL_CODES}
    failed = sum(by_code.values())
    reduced, literal_below = reduced_caps(wire, row["t"], res.get("max_tokens", 8192))
    f = min(1.0, (failed + len(reduced)) / loops) if loops > 0 else None  # T2-1: undefined with 0 loops
    f_sens = failed / loops if loops > 0 else None
    plan = res.get("plan", {})
    return {"loops": loops, "failed": failed, "by_code": by_code, "reduced_caps": len(reduced), "reduced_values": reduced,
            "below_cap_full_session_values": literal_below,
            "f": f, "f_without_reduced": f_sens, "h": by_code["tool.loop_limit"],
            "approved": g.get("proposals", {}).get("approved", 0),
            "committed": res.get("final", {}).get("committed") is True,
            "plan_refused": plan.get("real_path") != "ok", "plan_status": plan.get("status", ""),
            "usd": res.get("wire_log_totals", {}).get("charged_usd", 0.0), "wall_ms": res.get("wall_ms", 0)}


def config_problem(row, res):
    want = {"role_max_tokens": row["t"], "role_tool_turns": row["k"], "session_output_tokens": SESSION_TOKENS,
            "seed": row["seed"]}
    bad = [f"{k}={res.get(k)} (want {v})" for k, v in want.items() if res.get(k) != v]
    if res.get("brief", {}).get("id") != row["brief"]:
        bad.append(f"brief.id={res.get('brief', {}).get('id')} (want {row['brief']})")
    return "; ".join(bad)


def analyse_row(root, row):
    tries = attempts(root, row["folder"])
    reached = [a for a in tries if a[2] is not None and tokens_of(a[2]) > 0]
    info = {"pos": row["pos"], "block": row["block"], "cell": [row["t"], row["k"]], "folder": row["folder"],
            "attempts_found": [a[1] for a in tries], "used": None, "missing": None, "song": None,
            "booked_not_billed_usd": sum(booked_not_billed(a[3]) for a in tries if a not in reached[-1:]),
            "end_utc": None}
    if not tries:
        info["missing"] = "no folder (not run: cut, time stop or reserve limit)"
        return info
    if not reached:
        info["missing"] = "no attempt reached the model (0-token refusals only)"
        return info
    n, name, res, wire = reached[-1]
    info["used"], info["end_utc"] = name, res.get("utc")
    totals = res.get("wire_log_totals", {})
    msgs = " ".join(str(w.get("failure_message", "")).lower() for w in wire if w.get("event") == "result")
    if problem := config_problem(row, res):
        info["missing"] = "configuration does not match the order row: " + problem
    elif totals.get("refused_by_cap", 0) > 0:
        info["missing"] = "cap stop inside the song (G4: operational)"
    elif any(b in msgs for b in BILLING):
        info["missing"] = "key refusal inside the song after tokens (G4: operational)"
    if info["missing"] is None:
        info["song"] = song(row, res, wire)
    return info


def mean(xs):
    return sum(xs) / len(xs) if xs else None


def contrasts(block):
    """Block-level contrasts; block maps cell -> song. Tokens is None when any f is undefined (T2-1)."""
    f = {c: block[c]["f"] for c in CELLS}
    tok = None if None in f.values() else mean([f[(400, 4)], f[(400, 8)]]) - mean([f[(1500, 4)], f[(1500, 8)]])
    h = mean([block[(400, 4)]["h"], block[(1500, 4)]["h"]]) - mean([block[(400, 8)]["h"], block[(1500, 8)]["h"]])
    a = mean([block[(400, 8)]["approved"], block[(1500, 8)]["approved"]]) - \
        mean([block[(400, 4)]["approved"], block[(1500, 4)]["approved"]])
    return {"tokens": tok, "turns_h": h, "turns_approved": a}


def nearest_rank(sorted_xs, p):
    return sorted_xs[max(1, math.ceil(p / 100 * len(sorted_xs))) - 1]


def bootstrap(per_block):
    """T2-6: one Random(20261209); each resample = choices(complete blocks, k=n); the three estimands on the same
    resample in a fixed order. The tokens estimand uses the resampled blocks whose f is defined."""
    names = ("tokens", "turns_h", "turns_approved")
    if not per_block:
        return {k: None for k in names}
    rng = random.Random(SEED)
    draws = {k: [] for k in names}
    for _ in range(RESAMPLES):
        pick = rng.choices(per_block, k=len(per_block))
        for k in names:
            vals = [c[k] for c in pick if c[k] is not None]
            if vals:
                draws[k].append(mean(vals))
    out = {}
    for k in names:
        xs = sorted(draws[k])
        out[k] = [nearest_rank(xs, 5), nearest_rank(xs, 95)] if xs else None
    return out


def analyse(root, order_path):
    order = read_order(order_path)
    raw = open(order_path, "rb").read()
    rows = [analyse_row(root, r) for r in order]
    blocks = {}
    for r in rows:
        blocks.setdefault(r["block"], []).append(r)
    complete = {b: {tuple(r["cell"]): r["song"] for r in rs} for b, rs in sorted(blocks.items())
                if len(rs) == 4 and all(r["song"] is not None for r in rs)}  # T2-2
    incomplete = [b for b in sorted(blocks) if b not in complete]
    per_block = [dict(contrasts(complete[b]), block=b) for b in complete]
    n = len(per_block)
    tok_blocks = [c for c in per_block if c["tokens"] is not None]
    est = {"tokens": mean([c["tokens"] for c in tok_blocks]), "turns_h": mean([c["turns_h"] for c in per_block]),
           "turns_approved": mean([c["turns_approved"] for c in per_block])}
    ci = bootstrap(per_block)

    # Decision rules (protocol section 3; T2-5 tolerance; G5 billed USD), over complete blocks.
    tok_set = {c["block"] for c in tok_blocks}
    f1500 = [complete[b][c]["f"] for b in sorted(tok_set) for c in CELLS if c[0] == 1500]
    done = {t: sum(complete[b][c]["committed"] for b in complete for c in CELLS if c[0] == t) for t in (400, 1500)}
    usd = {t: mean([complete[b][c]["usd"] for b in complete for c in CELLS if c[0] == t]) for t in (400, 1500)}
    tol = (2 * n) // 24
    rule = {
        "mean_f_1500": {"value": mean(f1500), "holds": mean(f1500) is not None and mean(f1500) <= 0.30},
        "tokens_lower_bound": {"value": ci["tokens"][0] if ci["tokens"] else None,
                               "holds": bool(ci["tokens"]) and ci["tokens"][0] > 0},
        "completed_1500_vs_400": {"value": [done[1500], done[400], tol], "holds": n > 0 and done[1500] >= done[400] - tol},
        "usd_1500_vs_400": {"value": [usd[1500], usd[400]], "holds": n > 0 and usd[1500] <= 2 * usd[400]},
        "turns_h_excludes_0": {"value": ci["turns_h"], "holds": bool(ci["turns_h"]) and ci["turns_h"][0] > 0},
        "turns_approved_excludes_0": {"value": ci["turns_approved"],
                                      "holds": bool(ci["turns_approved"]) and ci["turns_approved"][0] > 0},
    }
    tokens_pos = all(rule[k]["holds"] for k in ("mean_f_1500", "tokens_lower_bound", "completed_1500_vs_400", "usd_1500_vs_400"))
    turns_pos = rule["turns_h_excludes_0"]["holds"] and rule["turns_approved_excludes_0"]["holds"]

    # Sensitivity (section 35): f without the reduced caps.
    sens = []
    for b in sorted(tok_set):
        s = {c: complete[b][c]["f_without_reduced"] for c in CELLS}
        sens.append(mean([s[(400, 4)], s[(400, 8)]]) - mean([s[(1500, 4)], s[(1500, 8)]]))

    return {"label": LABEL, "root": os.path.basename(os.path.normpath(root)),
            "order_sha256": hashlib.sha256(raw).hexdigest(),
            "order_sha256_lf": hashlib.sha256(raw.replace(b"\r\n", b"\n")).hexdigest(),
            "bootstrap": {"seed": SEED, "resamples": RESAMPLES, "percentiles": "nearest-rank 5th and 95th"},
            "rows": rows, "complete_blocks": sorted(complete), "incomplete_blocks": incomplete,
            "n_complete": n, "n_tokens_blocks": len(tok_blocks), "per_block": per_block,
            "estimates": est, "intervals_90": ci, "rules": rule, "tokens_positive": tokens_pos,
            "turns_positive": turns_pos, "k_star": 8 if turns_pos else 4,
            "sensitivity_tokens_without_reduced_caps": mean(sens),
            "role_literals": [{"request": a, "source": b, "literal": n} for a, b, n in ROLE_LITERALS],
            "max_output_tokens_default": MAX_OUTPUT_TOKENS, "cells": cell_table(rows, complete, tok_set)}


def cell_table(rows, complete, tok_set):
    out = []
    for c in CELLS:
        rs = [r for r in rows if tuple(r["cell"]) == c]
        ss = [r["song"] for r in rs if r["song"] is not None]
        cs = [complete[b][c] for b in complete]  # complete-block songs
        fs = [complete[b][c]["f"] for b in sorted(tok_set)]
        reduced_values = sorted(v for s in ss for v in s["reduced_values"])
        literal_values = sorted(set(v for s in ss for v in s["below_cap_full_session_values"]))
        out.append({
            "cell": list(c), "rows_planned": len(rs), "analysable": len(ss), "complete_blocks": len(cs),
            "committed": sum(s["committed"] for s in cs), "committed_all": sum(s["committed"] for s in ss),
            "plan_refused": sum(s["plan_refused"] for s in cs), "f_undefined": sum(s["f"] is None for s in cs),
            "loops": sum(s["loops"] for s in cs), "failed": sum(s["failed"] for s in cs),
            "by_code": {k: sum(s["by_code"][k] for s in cs) for k in FAIL_CODES},
            "reduced_caps": sum(s["reduced_caps"] for s in cs), "reduced_cap_values_all": reduced_values,
            "below_cap_full_session_values_seen": literal_values,
            "full_session_values": sorted(full_session_values(c[0], 8192, None)),
            "mean_f": mean(fs), "mean_h": mean([s["h"] for s in cs]), "mean_approved": mean([s["approved"] for s in cs]),
            "usd_mean": mean([s["usd"] for s in cs]), "usd_max": max([s["usd"] for s in cs], default=None),
            "usd_all_rows": sum(s["usd"] for s in ss),
            "booked_not_billed_usd": sum(r["booked_not_billed_usd"] for r in rs),
            "wall_ms_mean": mean([s["wall_ms"] for s in cs])})
    return out


def fmt(x, d=4):
    if x is None:
        return "n/a"
    if isinstance(x, bool):
        return "yes" if x else "no"
    if isinstance(x, float):
        return f"{x:.{d}f}"
    return str(x)


def ci_text(ci):
    return f"( {fmt(ci[0])} , {fmt(ci[1])} )" if ci else "not estimable"


def markdown(r):
    L = [f"# T2 analysis ({r['label']})", "",
         f"Root folder: `{r['root']}`. Order file sha256 {r['order_sha256']} (LF-normalised {r['order_sha256_lf']}).",
         f"Complete blocks: {r['n_complete']} (tokens estimand: {r['n_tokens_blocks']}). Incomplete blocks: "
         f"{', '.join(map(str, r['incomplete_blocks'])) or 'none'}. Bootstrap: random.Random({SEED}), {RESAMPLES} "
         "resamples of complete blocks, nearest-rank 5th/95th percentiles.", "",
         "## T2-T1. Per cell (complete blocks; `all` columns over every analysable row)", "",
         "| Cell (tokens, turns) | Rows planned | Analysable | Complete blocks | Songs committed (all) | Plan refused | "
         "f undefined | Role loops | Failed loops | of which tool_input / truncated / loop_limit / budget.tokens / "
         "reduced cap | Mean f | Mean h | Mean approvals | Billed USD mean (max) | Billed USD all rows | "
         "Booked not billed USD | Wall time mean (s) |",
         "|" + "---|" * 18]
    for c in r["cells"]:
        b = c["by_code"]
        codes = " / ".join(str(b[k]) for k in FAIL_CODES) + f" / {c['reduced_caps']}"
        wall = c["wall_ms_mean"] / 1000 if c["wall_ms_mean"] is not None else None
        L.append(f"| ({c['cell'][0]}, {c['cell'][1]}) | {c['rows_planned']} | {c['analysable']} | {c['complete_blocks']} | "
                 f"{c['committed']} ({c['committed_all']}) | {c['plan_refused']} | {c['f_undefined']} | {c['loops']} | "
                 f"{c['failed'] + c['reduced_caps']} | {codes} | {fmt(c['mean_f'])} | {fmt(c['mean_h'])} | "
                 f"{fmt(c['mean_approved'])} | {fmt(c['usd_mean'])} ({fmt(c['usd_max'])}) | {fmt(c['usd_all_rows'])} | "
                 f"{fmt(c['booked_not_billed_usd'])} | {fmt(wall, 1)} |")
    L += ["", "Full-session request limits (rulings section 41; source 8555d5e46, each through "
          f"min(literal, max({MAX_OUTPUT_TOKENS}, role cap)) at role.cpp:346):"]
    L += [f"- {x['request']} ({x['source']}): {x['literal']}" for x in r["role_literals"]]
    L += ["", "Per cell: full-session values (with run max_tokens 8192; the plan limit is each song's first dispatch); "
          "below-cap dispatches that are full-session values (not counted); reduced-cap values (counted), all analysable rows:"]
    L += [f"- ({c['cell'][0]}, {c['cell'][1]}): full {c['full_session_values']}; below cap, not counted "
          f"{c['below_cap_full_session_values_seen'] or 'none'}; reduced {c['reduced_cap_values_all'] or 'none'}"
          for c in r["cells"]]
    e, ci = r["estimates"], r["intervals_90"]
    L += ["", "## T2-T2. Estimands", "", "| Estimand | n blocks | Estimate | 90% bootstrap ( lo , hi ) | Favourable direction |",
          "|---|---|---|---|---|",
          f"| Tokens effect on f (400 minus 1500) | {r['n_tokens_blocks']} | {fmt(e['tokens'])} | {ci_text(ci['tokens'])} | > 0 |",
          f"| Turns effect on h (4 minus 8) | {r['n_complete']} | {fmt(e['turns_h'])} | {ci_text(ci['turns_h'])} | > 0 |",
          f"| Turns effect on approvals (8 minus 4) | {r['n_complete']} | {fmt(e['turns_approved'])} | "
          f"{ci_text(ci['turns_approved'])} | > 0 |",
          f"| Sensitivity: tokens effect, f without reduced caps | {r['n_tokens_blocks']} | "
          f"{fmt(r['sensitivity_tokens_without_reduced_caps'])} | (point only) | > 0 |"]
    u = r["rules"]
    done, usd = u["completed_1500_vs_400"]["value"], u["usd_1500_vs_400"]["value"]
    ratio = usd[0] / usd[1] if usd[0] is not None and usd[1] else None
    L += ["", "## T2-T3. Decision rules", "", "| Rule | Threshold | Value | Holds? |", "|---|---|---|---|",
          f"| Mean f at 1500 | <= 0.30 | {fmt(u['mean_f_1500']['value'])} | {fmt(u['mean_f_1500']['holds'])} |",
          f"| Tokens effect lower bound | > 0 | {fmt(u['tokens_lower_bound']['value'])} | {fmt(u['tokens_lower_bound']['holds'])} |",
          f"| Completed songs 1500 vs 400 | >= 400 - floor(2n/24) | {done[0]} vs {done[1]} - {done[2]} | "
          f"{fmt(u['completed_1500_vs_400']['holds'])} |",
          f"| Mean USD/song 1500 / 400 | <= 2 | {fmt(usd[0])} / {fmt(usd[1])} = {fmt(ratio)} | "
          f"{fmt(u['usd_1500_vs_400']['holds'])} |",
          f"| Tokens positive | all four above | | {fmt(r['tokens_positive'])} |",
          f"| Turns: h interval excludes 0 (fav.) | lo > 0 | {ci_text(ci['turns_h'])} | {fmt(u['turns_h_excludes_0']['holds'])} |",
          f"| Turns: approvals interval excludes 0 (fav.) | lo > 0 | {ci_text(ci['turns_approved'])} | "
          f"{fmt(u['turns_approved_excludes_0']['holds'])} |",
          f"| Turns positive; k* | both above | k* = {r['k_star']} | {fmt(r['turns_positive'])} |",
          "", "## T2-T4. Incomplete blocks and missing rows", "",
          "| Block | Row | Cell | Reason | Attempts found |", "|---|---|---|---|---|"]
    for row in r["rows"]:
        if row["block"] in r["incomplete_blocks"] and row["song"] is None:
            L.append(f"| {row['block']} | {row['pos']} | ({row['cell'][0]}, {row['cell'][1]}) | {row['missing']} | "
                     f"{', '.join(row['attempts_found']) or 'none'} |")
    L += ["", "Songs with undefined f (0 role loops; left out of the tokens estimand only, T2-1): " +
          (", ".join(f"row {x['pos']}" for x in r["rows"] if x["song"] and x["song"]["f"] is None) or "none"), "",
          "## T2-T5. Per block log (from result.json; preceding MIDI batch and key are in T2-run.log)", "",
          "| Block | Rows | Attempt folders used | Row end times (utc) | Complete |", "|---|---|---|---|---|"]
    for b in sorted({x["block"] for x in r["rows"]}):
        rs = [x for x in r["rows"] if x["block"] == b]
        L.append(f"| {b} | {rs[0]['pos']}-{rs[-1]['pos']} | {', '.join(x['used'] or '-' for x in rs)} | "
                 f"{', '.join(x['end_utc'] or '-' for x in rs)} | {fmt(b in r['complete_blocks'])} |")
    return "\n".join(L) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", required=True)
    ap.add_argument("--order", required=True)
    ap.add_argument("--md", required=True)
    ap.add_argument("--json", required=True)
    a = ap.parse_args()
    r = analyse(a.root, a.order)
    with open(a.json, "w", encoding="utf-8", newline="\n") as f:
        json.dump(r, f, indent=1, sort_keys=True)
        f.write("\n")
    with open(a.md, "w", encoding="utf-8", newline="\n") as f:
        f.write(markdown(r))
    print(f"complete blocks {r['n_complete']}; tokens positive {r['tokens_positive']}; turns positive "
          f"{r['turns_positive']}; k* {r['k_star']}")


if __name__ == "__main__":
    main()
