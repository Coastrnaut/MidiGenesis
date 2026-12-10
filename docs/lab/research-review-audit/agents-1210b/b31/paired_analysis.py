"""Paired binary analysis for T1b and RR-1 (MIDI lane exploratory studies; not evidence).

Specs: t1b-protocol.md (sections 5-7, B1-B2), rr-replication-protocol.md (section 4, C2),
midi-lane-studies-protocol.md section 2 with A1-A2, rulings-2026-12-10.md sections 34 (G1-G5, T1b, RR) and 36
(true method 10), agents-1210b/b4 (table shells).

Steps: read bench cells.jsonl (process fields only), dedupe per G2, classify per G3/G4, pair, build the 2x2,
compute Newcombe method 10 (primary) and method 8 (sensitivity row) at 90%, apply the frozen rules, write markdown
and JSON.

Usage:
  python -I paired_analysis.py t1b --line L1=DIR_OR_CELLS_JSONL ... --line L6=... \
      [--billed L1=USD ...] [--booked L1=USD ...] --md OUT.md --json OUT.json
  python -I paired_analysis.py rr1 --line RR-1=DIR_OR_CELLS_JSONL [--t1-line T1=DIR_OR_CELLS_JSONL ...] \
      [--billed RR-1=USD] [--billed RR-1:claude-tools=USD ...] --md OUT.md --json OUT.json
A --line name may repeat (several files of one line are read in the order given). A line not given was not run.
"""
import argparse
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from newcombe import paired_interval  # noqa: E402

LEVEL = 0.90
FIELDS = ("arm", "prompt", "seed", "status", "error", "repairs", "requests", "tool_calls", "usd",
          "input_tokens", "output_tokens")
PROMPTS = {"P%03d" % i for i in range(1, 31)}
TOOLS, DIRECT = "claude-tools", "claude-direct-mgl"
T1B_LINES = {"L1": ("medium", 4, 6), "L2": ("medium", 4, 12), "L3": ("medium", 5, 12),
             "L4": ("medium", 5, 6), "L5": ("high", 4, 6), "L6": ("high", 4, 12)}
T1_PUBLISHED = (34, 20, 1, 5)  # t1-report.md: tools first; both ok, tools only, direct only, neither
MODEL_CODES = ("response.", "tool.", "bench.real.", "mgl.", "provider.refusal", "provider.max_tokens")
CAP_CODES = ("budget.", "real.cap", "real.combined_cap", "consent.max_")
OUTCOMES = ("accepted", "failed")


# ---------- reading, G2 dedupe, G3/G4 classification ----------

def read_cells(path):
    """Records of one cells.jsonl (or DIR/cells.jsonl), keeping process fields only. Missing file: no records."""
    if os.path.isdir(path):
        path = os.path.join(path, "cells.jsonl")
    if not os.path.exists(path):
        return []
    out = []
    with open(path, encoding="utf-8") as fh:
        for no, line in enumerate(fh, 1):
            if line.strip():
                rec = json.loads(line)
                out.append({k: rec.get(k) for k in FIELDS} | {"file": path, "row": no})
    return out


def tokens(rec):
    return (rec.get("input_tokens") or 0) + (rec.get("output_tokens") or 0)


def code(rec):
    """Failure code: the error up to ':', plus the first mgl diagnostic code for invalid plans."""
    err = rec.get("error") or ""
    head = err.split(":")[0].strip()
    m = re.search(r"\bmgl\.[a-z_]+(?:\.[a-z_]+)*", err[len(head):])
    return head + "/" + m.group(0) if head == "bench.real.invalid_plan" and m else head


def classify(rec):
    """accepted (status ok, A1) | failed (an outcome) | refused (G3) | cap (G4)."""
    if rec.get("status") == "ok":
        return "accepted"
    c = code(rec)
    if c.startswith(CAP_CODES):
        return "cap"
    if tokens(rec) == 0 or ((rec.get("output_tokens") or 0) == 0 and not c.startswith(MODEL_CODES)):
        return "refused"
    return "failed"


def dedupe(line, records):
    """G2: per (line, arm, prompt, seed) the last attempt that reached the model; if none did, the last attempt."""
    groups = {}
    for rec in records:
        groups.setdefault((line, rec["arm"], rec["prompt"], rec["seed"]), []).append(rec)
    finals, superseded = {}, []
    for key, recs in groups.items():
        reached = [r for r in recs if tokens(r) > 0]
        final = reached[-1] if reached else recs[-1]
        finals[key] = final | {"attempts": len(recs)}
        superseded += [{"key": list(key), "row": r["row"], "tokens": tokens(r), "error": r.get("error") or ""}
                       for r in recs if r is not final]
    return finals, superseded


def load_lines(specs):
    """specs: list of NAME=PATH. Returns {name: {"finals", "superseded", "files"}} in first-seen order."""
    raw = {}
    for spec in specs:
        name, _, path = spec.partition("=")
        raw.setdefault(name, []).append(path)
    lines = {}
    for name, paths in raw.items():
        records = [r for p in paths for r in read_cells(p)]
        finals, superseded = dedupe(name, records)
        lines[name] = {"finals": finals, "superseded": superseded, "files": paths, "records": len(records)}
    return lines


def parse_money(specs):
    out = {}
    for spec in specs or []:
        k, _, v = spec.partition("=")
        out[k] = float(v)
    return out


# ---------- pairing and intervals ----------

def pair_up(first, second):
    """first/second: {pair key: final record}. Cells e, f, g, h with the first arm/limit as 'first'."""
    idx = lambda a, b: 0 if a and b else 1 if a else 2 if b else 3  # noqa: E731
    res = {"primary": [0, 0, 0, 0], "sensitivity": [0, 0, 0, 0], "excluded": [], "missing": []}
    for k in sorted(set(first) | set(second)):
        a, b = first.get(k), second.get(k)
        if a is None or b is None:
            res["missing"].append({"pair": list(k), "absent": "first" if a is None else "second"})
            continue
        ca, cb = classify(a), classify(b)
        i = idx(ca == "accepted", cb == "accepted")
        res["sensitivity"][i] += 1
        if ca in OUTCOMES and cb in OUTCOMES:
            res["primary"][i] += 1
        else:
            res["excluded"].append({"pair": list(k), "first": [ca, a.get("error") or ""],
                                    "second": [cb, b.get("error") or ""]})
    for t in ("primary", "sensitivity"):
        res[t + "_m10"] = paired_interval(*res[t], level=LEVEL, method=10)
        res[t + "_m8"] = paired_interval(*res[t], level=LEVEL, method=8)
    return res


def by_pair(finals, arm=None):
    return {(k[2], k[3]): r for k, r in finals.items() if arm is None or k[1] == arm}


def check_records(name, finals, arms, seeds):
    """Out-of-protocol records are listed and dropped (b4 checks 2-3)."""
    bad = []
    for k, r in list(finals.items()):
        if r["arm"] not in arms or r["seed"] not in seeds or r["prompt"] not in PROMPTS:
            bad.append({"line": name, "arm": r["arm"], "prompt": r["prompt"], "seed": r["seed"]})
            del finals[k]
    return bad


def line_stats(name, finals, superseded, billed, booked, arm=None):
    recs = [r for k, r in finals.items() if arm is None or k[1] == arm]
    cls = [classify(r) for r in recs]
    key = name if arm is None else name + ":" + arm
    return {"cells": len(recs), "ok": cls.count("accepted"),
            "loop_limit": sum(1 for r in recs if code(r) == "tool.loop_limit"),
            "other_failed": sum(1 for r, c in zip(recs, cls) if c == "failed" and code(r) != "tool.loop_limit"),
            "refused": cls.count("refused"), "cap": cls.count("cap"),
            "reached": sum(1 for r in recs if tokens(r) > 0),
            "billing_reruns": sum(1 for s in superseded if arm is None or s["key"][1] == arm),
            "requests": sum(r.get("requests") or 0 for r in recs), "repairs": sum(r.get("repairs") or 0 for r in recs),
            "tool_calls": sum(r.get("tool_calls") or 0 for r in recs),
            "cells_usd": sum(r.get("usd") or 0.0 for r in recs),
            "billed_usd": billed.get(key), "booked_usd": booked.get(key)}


def failure_codes(recs):
    out = {}
    for r in recs:
        if classify(r) == "failed":
            out[code(r)] = out.get(code(r), 0) + 1
    return dict(sorted(out.items()))


def div(a, b):
    return None if a is None or not b else a / b


def usd_per_accepted(stats_list, field="billed_usd"):
    """USD per accepted cell. billed_usd (--billed) is the G5 source; cells_usd is only a labelled sensitivity.
    per_accepted is None (not estimable) when a billed value is missing or no cell was accepted."""
    ok = sum(s["ok"] for s in stats_list)
    vals = [s[field] for s in stats_list]
    usd = None if not vals or any(v is None for v in vals) else sum(vals)
    note = ("billed USD not given" if usd is None else "0 accepted cells" if not ok else None)
    return {"usd": usd, "ok": ok, "per_accepted": None if note else usd / ok, "note": note,
            "source": "billed (G5)" if field == "billed_usd" else "cells.jsonl usd (sensitivity, not G5)"}


# ---------- T1b ----------

def analyse_t1b(lines, billed, booked):
    checks = []
    for name in lines:
        if name not in T1B_LINES:
            sys.exit("unknown T1b line " + name)
        checks += check_records(name, lines[name]["finals"], {TOOLS}, {T1B_LINES[name][1]})
    stats = {n: line_stats(n, lines[n]["finals"], lines[n]["superseded"], billed, booked) for n in lines}
    by_limit = {}
    for n, (effort, _seed, it) in T1B_LINES.items():
        if n in lines:
            by_limit.setdefault((effort, it), {}).update(by_pair(lines[n]["finals"]))
    medium = pair_up(by_limit.get(("medium", 12), {}), by_limit.get(("medium", 6), {}))
    high = pair_up(by_limit.get(("high", 12), {}), by_limit.get(("high", 6), {}))

    m12 = [stats[n] for n in ("L2", "L3") if n in stats]
    m6 = [stats[n] for n in ("L1", "L4") if n in stats]
    run12 = sum(s["reached"] for s in m12)
    ll12 = sum(s["loop_limit"] for s in m12)
    thr = 3 if run12 >= 60 else int(0.05 * run12)  # T1b-1: rounds down
    rule_a = None if run12 == 0 else ll12 <= thr  # rulings 45: no @12 cell reached the model -> not estimable
    ci = medium["primary_m10"]
    rule_b = ci is not None and ci["estimate"] >= 0 and ci["lower"] > -0.05
    c12, c6 = usd_per_accepted(m12), usd_per_accepted(m6)
    ratio = div(c12["per_accepted"], c6["per_accepted"])
    rule_c = ratio is not None and ratio <= 1.25
    c_note = None if ratio is not None else "not estimable: @12 %s; @6 %s" % (c12["note"] or "ok", c6["note"] or "ok")
    s12, s6 = usd_per_accepted(m12, "cells_usd"), usd_per_accepted(m6, "cells_usd")
    sens = {"at_12": s12, "at_6": s6, "ratio": div(s12["per_accepted"], s6["per_accepted"])}
    pairs_cost = complete_pair_cost(lines, medium)

    hi = high["primary_m10"]
    extra = []
    if rule_a is None:
        verdict = "not estimable at 12"
        extra.append("no @12 medium cell reached the model (%d @12 medium records; lines run: %s)" % (
            sum(s["cells"] for s in m12), ", ".join(n for n in ("L2", "L3") if n in stats) or "none"))
    elif not rule_a:
        verdict = "12 still binding"
    elif "billed USD not given" in (c12["note"], c6["note"]):  # rulings 45 addendum
        verdict = "not estimable at 12: billed USD not given"
        extra.append("(c) " + c_note)
    elif rule_b and rule_c:
        verdict = "12 supports a default change"
        if hi is not None and hi["estimate"] < 0:
            extra.append("not supported at high effort; the default stays 6")
    else:
        verdict = "no gain per USD shown at 12"
        if rule_b and not rule_c and ratio is not None:
            extra.append("12 not cost-effective; 9 untested")
        if c_note:
            extra.append("(c) " + c_note)
    codes = {}
    for n, (effort, _s, it) in T1B_LINES.items():
        if n in lines:
            for c, k in failure_codes(lines[n]["finals"].values()).items():
                codes.setdefault(c, {}).setdefault("%s@%d" % (effort, it), 0)
                codes[c]["%s@%d" % (effort, it)] += k
    return {"study": "T1b", "level": LEVEL, "lines_run": list(lines), "lines_not_run": [n for n in T1B_LINES if n not in lines],
            "medium": medium, "high": high, "per_line": stats, "failure_codes": codes, "out_of_protocol": checks,
            "superseded": {n: lines[n]["superseded"] for n in lines},
            "rules": {"a": {"loop_limit_12": ll12, "run_12": run12, "threshold": thr, "holds": rule_a},
                      "b": {"estimate": ci and ci["estimate"], "lower": ci and ci["lower"], "holds": rule_b},
                      "c": {"at_12": c12, "at_6": c6, "ratio": ratio, "holds": rule_c,
                            "note": c_note, "sensitivity_cells_usd": sens, "complete_pairs": pairs_cost}},
            "verdict": verdict, "verdict_extra": extra,
            "high_estimate_below_0": None if hi is None else hi["estimate"] < 0}


def complete_pair_cost(lines, medium):
    """T1b-2 side row: cells.jsonl usd per accepted over primary complete pairs only."""
    excluded = {tuple(x["pair"]) for x in medium["excluded"]} | {tuple(x["pair"]) for x in medium["missing"]}
    out = {}
    for it, names in ((12, ("L2", "L3")), (6, ("L1", "L4"))):
        recs = [r for n in names if n in lines for k, r in lines[n]["finals"].items() if (k[2], k[3]) not in excluded]
        ok = sum(1 for r in recs if classify(r) == "accepted")
        usd = sum(r.get("usd") or 0.0 for r in recs)
        out[str(it)] = {"usd": usd, "ok": ok, "per_accepted": usd / ok if ok else None, "source": "cells.jsonl usd"}
    a, b = out["12"]["per_accepted"], out["6"]["per_accepted"]
    out["ratio"] = div(a, b)
    return out


# ---------- RR-1 ----------

def analyse_rr1(lines, t1_lines, billed, booked):
    if set(lines) != {"RR-1"}:
        sys.exit("rr1 needs exactly one line name, RR-1")
    fin = lines["RR-1"]["finals"]
    checks = check_records("RR-1", fin, {TOOLS, DIRECT}, {31, 32})
    res = pair_up(by_pair(fin, TOOLS), by_pair(fin, DIRECT))
    ci = res["primary_m10"]
    verdict = "T1 replicated" if ci is not None and ci["lower"] > 0 else "not replicated"
    if t1_lines:
        tf = {k: r for n in t1_lines for k, r in t1_lines[n]["finals"].items()}
        t1 = pair_up(by_pair(tf, TOOLS), by_pair(tf, DIRECT))["primary"]
        t1_source = "cells.jsonl: " + ", ".join(f for n in t1_lines for f in t1_lines[n]["files"])
    else:
        t1, t1_source = list(T1_PUBLISHED), "t1-report.md published table"
    pooled = [a + b for a, b in zip(t1, res["primary"])]
    sup = lines["RR-1"]["superseded"]
    arms = {arm: line_stats("RR-1", fin, sup, billed, booked, arm) for arm in (TOOLS, DIRECT)}
    for arm in arms:
        arms[arm]["usd_per_accepted"] = usd_per_accepted([arms[arm]])
        arms[arm]["usd_per_accepted_sensitivity"] = usd_per_accepted([arms[arm]], "cells_usd")
        arms[arm]["failure_codes"] = failure_codes(r for k, r in fin.items() if k[1] == arm)
    t, d = arms[TOOLS]["usd_per_accepted"]["per_accepted"], arms[DIRECT]["usd_per_accepted"]["per_accepted"]
    return {"study": "RR-1", "level": LEVEL, "pairs": res, "verdict": verdict, "out_of_protocol": checks,
            "superseded": sup, "per_arm": arms, "line_billed_usd": billed.get("RR-1"), "line_booked_usd": booked.get("RR-1"),
            "t1": {"table": t1, "source": t1_source, "m10": paired_interval(*t1, level=LEVEL, method=10),
                   "m8": paired_interval(*t1, level=LEVEL, method=8), "printed": [0.208, 0.420]},
            "pooled": {"table": pooled, "m10": paired_interval(*pooled, level=LEVEL, method=10),
                       "m8": paired_interval(*pooled, level=LEVEL, method=8), "note": "descriptive only; no verdict"},
            "t1_rules_descriptive": {"loop_limit_tools": arms[TOOLS]["loop_limit"], "tools_cells": arms[TOOLS]["cells"],
                                     "estimate": ci and ci["estimate"], "lower": ci and ci["lower"],
                                     "cost_ratio_tools_over_direct": div(t, d),
                                     "cost_ratio_sensitivity_cells_usd": div(
                                         arms[TOOLS]["usd_per_accepted_sensitivity"]["per_accepted"],
                                         arms[DIRECT]["usd_per_accepted_sensitivity"]["per_accepted"])}}


# ---------- output ----------

def f6(x):
    return "n/a" if x is None else "%.6f" % x


def iv(r):
    return "not estimable (n = 0)" if r is None else "%s (%s, %s)" % (f6(r["estimate"]), f6(r["lower"]), f6(r["upper"]))


def md_2x2(title, first, second, res, table):
    e, f, g, h = res[table]
    m10, m8 = res[table + "_m10"], res[table + "_m8"]
    return [title, "", "| | %s ok | %s failed | Total |" % (first, first), "|---|---|---|---|",
            "| %s ok | %d | %d | %d |" % (second, e, g, e + g), "| %s failed | %d | %d | %d |" % (second, f, h, f + h),
            "| Total | %d | %d | %d |" % (e + f, g + h, e + f + g + h), "",
            "Difference %s - %s, 90%% interval: method 10 %s; method 8 (sensitivity) %s; n pairs %d." % (
                first, second, iv(m10), iv(m8), e + f + g + h), ""]


def md_lists(res):
    out = ["Excluded pairs (primary): %d" % len(res["excluded"])]
    out += ["- %s: first %s, second %s" % (x["pair"], x["first"], x["second"]) for x in res["excluded"]]
    out += ["", "Missing pairs (a side not run): %d" % len(res["missing"])]
    out += ["- %s: %s absent" % (x["pair"], x["absent"]) for x in res["missing"]]
    return out + [""]


def md_t1b(r):
    L = ["# T1b analysis (exploratory, not evidence)", "",
         "Lines run: %s; not run: %s." % (", ".join(r["lines_run"]) or "none", ", ".join(r["lines_not_run"]) or "none"), ""]
    L += md_2x2("## T1b-T1. Medium 2x2 (complete pairs)", "@12", "@6", r["medium"], "primary")
    L += md_lists(r["medium"])
    L += md_2x2("## T1b-T2. High replicate 2x2 (complete pairs; not a decision rule)", "@12", "@6", r["high"], "primary")
    L += md_2x2("## T1b-T3a. Medium sensitivity (refused and cap cells as not accepted)", "@12", "@6", r["medium"], "sensitivity")
    L += md_2x2("## T1b-T3b. High sensitivity", "@12", "@6", r["high"], "sensitivity")
    L += ["## T1b-T4. Per line", "",
          "| Line | Effort | Seed | Iter | Cells | ok | loop_limit | other failed | refused (excl.) | cap (excl.) | billing reruns | Requests | Repairs | Tool calls | Billed USD | Booked USD | cells.jsonl usd |",
          "|" + "---|" * 17]
    for n, (eff, seed, it) in T1B_LINES.items():
        s = r["per_line"].get(n)
        if s is None:
            L.append("| %s | %s | %d | %d | not run |||||||||||||" % (n, eff, seed, it))
            continue
        L.append("| %s | %s | %d | %d | %d | %d | %d | %d | %d | %d | %d | %d | %d | %d | %s | %s | %s |" % (
            n, eff, seed, it, s["cells"], s["ok"], s["loop_limit"], s["other_failed"], s["refused"], s["cap"],
            s["billing_reruns"], s["requests"], s["repairs"], s["tool_calls"], f6(s["billed_usd"]), f6(s["booked_usd"]),
            f6(s["cells_usd"])))
    a, b, c = r["rules"]["a"], r["rules"]["b"], r["rules"]["c"]
    yn = lambda x: "holds" if x else "fails"  # noqa: E731
    L += ["", "## T1b-T5. Decision rules (medium)", "", "| Rule | Threshold | Value | Holds? |", "|---|---|---|---|",
          "| (a) loop_limit @12 | <= %d of %d run | %d | %s |" % (a["threshold"], a["run_12"], a["loop_limit_12"],
                                                                "not estimable" if a["holds"] is None else yn(a["holds"])),
          "| (b) estimate, lower bound | >= 0, > -0.05 | %s, %s | %s |" % (f6(b["estimate"]), f6(b["lower"]), yn(b["holds"])),
          "| (c) USD/accepted 12 / 6 | <= 1.25 | %s / %s = %s (%s) | %s |" % (
              f6(c["at_12"]["per_accepted"]), f6(c["at_6"]["per_accepted"]),
              f6(c["ratio"]) if c["ratio"] is not None else c["note"], c["at_12"]["source"], yn(c["holds"])),
          "| (c) sensitivity, cells.jsonl usd (not G5) | | %s / %s = %s | |" % (
              f6(c["sensitivity_cells_usd"]["at_12"]["per_accepted"]), f6(c["sensitivity_cells_usd"]["at_6"]["per_accepted"]),
              f6(c["sensitivity_cells_usd"]["ratio"])),
          "| (c) complete pairs only (beside) | | %s / %s = %s (cells.jsonl usd) | |" % (
              f6(c["complete_pairs"]["12"]["per_accepted"]), f6(c["complete_pairs"]["6"]["per_accepted"]),
              f6(c["complete_pairs"]["ratio"])),
          "| Verdict | | %s | |" % "; ".join([r["verdict"]] + r["verdict_extra"]),
          "| High replicate estimate < 0? | | %s | |" % (
              "not estimable" if r["high_estimate_below_0"] is None else "yes" if r["high_estimate_below_0"] else "no"),
          "", "## T1b-T6. Failure codes by limit and effort", "",
          "| Code | medium@6 | medium@12 | high@6 | high@12 |", "|---|---|---|---|---|"]
    for cd, m in r["failure_codes"].items():
        L.append("| %s | %d | %d | %d | %d |" % (cd, m.get("medium@6", 0), m.get("medium@12", 0), m.get("high@6", 0), m.get("high@12", 0)))
    L += ["", "## Checks", "", "Out-of-protocol records dropped: %d" % len(r["out_of_protocol"])]
    L += ["- %s" % x for x in r["out_of_protocol"]]
    L += ["", "Superseded attempts (G2): %d" % sum(len(v) for v in r["superseded"].values())]
    L += ["- %s row %d tokens %d %s" % (x["key"], x["row"], x["tokens"], x["error"]) for v in r["superseded"].values() for x in v]
    return "\n".join(L) + "\n"


def md_rr1(r):
    p, t1, po, a = r["pairs"], r["t1"], r["pooled"], r["per_arm"]
    L = ["# RR-1 analysis: T1 replication (exploratory; not an RC1 entry)", ""]
    L += md_2x2("## RR-T1. RR-1 2x2 (complete pairs)", "tools", "direct", p, "primary")
    L += ["Verdict (replication criterion, 90%% method-10 lower bound > 0): **%s**." % r["verdict"], ""]
    L += md_lists(p)
    L += md_2x2("## RR-T1s. Sensitivity (refused and cap cells as not accepted)", "tools", "direct", p, "sensitivity")
    n_t1 = sum(t1["table"])
    L += ["## RR-T2. Beside T1", "", "| | Pairs | Tools ok | Direct ok | Difference | 90% interval, method 10 | method 8 | Note |",
          "|---|---|---|---|---|---|---|---|",
          "| T1 (seeds 2, 3) | %d | %d | %d | %s | %s | %s | %s; printed (0.208, 0.420) was method 8 (rulings 36) |" % (
              n_t1, t1["table"][0] + t1["table"][1], t1["table"][0] + t1["table"][2], f6(t1["m10"] and t1["m10"]["estimate"]),
              iv(t1["m10"]), iv(t1["m8"]), t1["source"])]
    for label, tab, m10, m8, note in (("RR-1 (seeds 31, 32)", p["primary"], p["primary_m10"], p["primary_m8"], "verdict: " + r["verdict"]),
                                      ("Pooled (descriptive)", po["table"], po["m10"], po["m8"], "no verdict")):
        L.append("| %s | %d | %d | %d | %s | %s | %s | %s |" % (label, sum(tab), tab[0] + tab[1], tab[0] + tab[2],
                                                               f6(m10 and m10["estimate"]), iv(m10), iv(m8), note))
    L += ["", "## RR-T3. Per arm", "",
          "| Arm | Cells | Accepted | refused (excl.) | cap (excl.) | billing reruns | Billed USD (G5) | USD per accepted (G5) | cells.jsonl usd per accepted (sensitivity, not G5) | Requests | Repairs | Tool calls | loop_limit | Failure codes |",
          "|" + "---|" * 14]
    for arm, s in a.items():
        u, v = s["usd_per_accepted"], s["usd_per_accepted_sensitivity"]
        L.append("| %s | %d | %d | %d | %d | %d | %s | %s | %s | %d | %d | %d | %d | %s |" % (
            arm, s["cells"], s["ok"], s["refused"], s["cap"], s["billing_reruns"], f6(u["usd"]),
            f6(u["per_accepted"]) if u["note"] is None else "not estimable: " + u["note"], f6(v["per_accepted"]), s["requests"], s["repairs"], s["tool_calls"], s["loop_limit"],
            ", ".join("%s %d" % kv for kv in s["failure_codes"].items()) or "none"))
    d = r["t1_rules_descriptive"]
    L += ["", "Line billed USD (G5): %s; booked: %s." % (f6(r["line_billed_usd"]), f6(r["line_booked_usd"])), "",
          "T1's rules (a)-(c), values only (no verdict words, b4 RR-b): loop_limit %d of %d tools cells; estimate %s, "
          "lower bound %s; tools/direct USD per accepted %s (G5), %s (cells.jsonl usd, sensitivity, not G5)." % (
              d["loop_limit_tools"], d["tools_cells"], f6(d["estimate"]), f6(d["lower"]),
              f6(d["cost_ratio_tools_over_direct"]), f6(d["cost_ratio_sensitivity_cells_usd"])),
          "", "## Checks", "", "Out-of-protocol records dropped: %d" % len(r["out_of_protocol"])]
    L += ["- %s" % x for x in r["out_of_protocol"]]
    L += ["", "Superseded attempts (G2): %d" % len(r["superseded"])]
    L += ["- %s row %d tokens %d %s" % (x["key"], x["row"], x["tokens"], x["error"]) for x in r["superseded"]]
    return "\n".join(L) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("study", choices=("t1b", "rr1"))
    ap.add_argument("--line", action="append", default=[], help="NAME=DIR_OR_CELLS_JSONL (repeatable)")
    ap.add_argument("--t1-line", action="append", default=[], help="rr1: T1 cells for the pooled row (default: published table)")
    ap.add_argument("--billed", action="append", help="NAME[:ARM]=USD from the wire log (G5)")
    ap.add_argument("--booked", action="append", help="NAME[:ARM]=USD booked, not billed")
    ap.add_argument("--md", required=True)
    ap.add_argument("--json", required=True)
    a = ap.parse_args(argv)
    lines, billed, booked = load_lines(a.line), parse_money(a.billed), parse_money(a.booked)
    if a.study == "t1b":
        res, md = analyse_t1b(lines, billed, booked), md_t1b
    else:
        res, md = analyse_rr1(lines, load_lines(a.t1_line), billed, booked), md_rr1
    with open(a.json, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(res, fh, indent=1, default=list)
        fh.write("\n")
    with open(a.md, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(md(res))
    return res


if __name__ == "__main__":
    main()
