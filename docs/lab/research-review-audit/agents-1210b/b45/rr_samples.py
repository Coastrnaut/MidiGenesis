"""RR arm samples (RR-1 direct cells as A, RR-2 = B, RR-3 = C, RR-4 = D draw 3, RR-5 = C) for the post-RC1
replication supplement (RR-1 split into RR-1a seed 31 and RR-1b seed 32 by rulings section 52; both folders are read
as one RR-1 sample). Exploratory, descriptive only; not evidence and not an RC1 entry.

Specs: rr-replication-protocol.md sections 2-4 and amendment C2 (seeds 31,32 and 21-30); rulings-2026-12-10.md
section 3 (the R-5 D1 rank route reused for RR-4), section 34 (G1-G5, the RR sample map), section 40 N3, section 45
(G2 "reached the model" = input + output tokens > 0, G3, billed USD only); agents-1210b/b4 Part 3 (RR-T4..RR-T6);
paper/v2/rp031-report.md section 5 steps 5-15 (cell value, ITT/PP, variance block, contrasts).
RR-1's own replication verdict is agents-1210b/b31 (paired_analysis.py rr1), not this script.

Three steps, none of which runs a binary or sends anything:
  lines  process facts per RR line: G2 dedupe, G3/G4 classes, the arm-sample cell map (RR-T4), billed USD against
         the 150.00 cap, the cut rule, the 6.00 per-brief tail alarm (aisong), and a CSV skeleton of RR cells
         for the offline scoring step.
  pools  RR-4 pool.json per brief and missing.csv for `studio lab rank --ranker composite`, exactly as R-5 D1.
  arms   after the offline realisation and scoring (engine seeds 1-5): the registered variance statistic per arm
         with and without RR samples (RR-T5) and RC1's arm contrasts recomputed descriptively (RR-T6).
         No tests, no p values, nothing joins the Holm family.

Usage:
  python -I -B rr_samples.py lines --bench RR-1a=DIR --bench RR-1b=DIR --bench RR-2=DIR --bench RR-4=DIR --aisong RR-3=DIR \
      --aisong RR-5=DIR [--rank RR-4=RANKDIR] [--billed RR-2=USD ...] [--booked RR-2=USD ...] [--cut RR-n] \
      [--cells-out rr-cells.csv] --md OUT.md --json OUT.json
  python -I -B rr_samples.py pools --line RR-4=DIR --out RANKDIR
  python -I -B rr_samples.py arms --cells ALL.csv [--brief-agg mean|median] --md OUT.md --json OUT.json
"""
import argparse
import csv
import glob
import json
import os
import re
import statistics
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "b31"))
from paired_analysis import CAP_CODES, PROMPTS, classify, code, dedupe, read_cells, tokens  # noqa: E402

BRIEFS = sorted(PROMPTS)
TOOLS, DIRECT = "claude-tools", "claude-direct-mgl"
CAP_USD, TAIL_USD = 150.00, 6.00
ORDER = ("RR-1", "RR-2", "RR-3", "RR-4", "RR-5")  # protocol section 3: run order and cut priority
# line -> kind, bench arms run, seeds, arm-sample arm, bench arm that gives the sample, nominal numbers (section 34)
LINES = {
    "RR-1": ("bench", (TOOLS, DIRECT), (31, 32), "A", DIRECT, "A6-A7"),
    "RR-2": ("bench", (TOOLS,), (31, 32), "B", TOOLS, "B6-B7"),
    "RR-3": ("aisong", None, (1,), "C", None, "C4"),
    "RR-4": ("bench", (DIRECT,), tuple(range(21, 31)), "D", DIRECT, "D3"),
    "RR-5": ("aisong", None, (1,), "C", None, "C5"),
}
EXPECTED = {"RR-1": 120, "RR-2": 60, "RR-3": 30, "RR-4": 300, "RR-5": 30}  # b4 Part 3 check 2
CLASSES = ("ok", "failed", "missing_s0", "not_run")
# ok: plan usable (realised offline); failed: model outcome, 0 under ITT; missing_s0: provider-refused (G3) or cap
# mid-cell (G4), out of the primary and 0 in the sensitivity row; not_run: never started (missing, not failed).
SAMPLE_CLASS = {"accepted": "ok", "failed": "failed", "refused": "missing_s0", "cap": "missing_s0"}


SPLIT = {"RR-1a": "RR-1", "RR-1b": "RR-1"}  # rulings section 52: RR-1 runs as RR-1a (seed 31) then RR-1b (seed 32)


def kv(specs):
    """NAME=VALUE list -> {line: [values in the order given]}; RR-1a/RR-1b fold into RR-1 (one sample, section 52)."""
    out = {}
    for s in specs or []:
        k, _, v = s.partition("=")
        out.setdefault(SPLIT.get(k, k), []).append(v)
    return out


def money(specs):
    """Billed or booked USD per line; the RR-1a and RR-1b values are summed into RR-1."""
    return {k: sum(float(x) for x in v) for k, v in kv(specs).items()}


# ---------- RR folders (rulings section 62): the final folder is the cell; -segN-copy folders are evidence ----------
# On a key refusal rr.sh copies the folder to <folder>-seg<N>-copy and resumes in <folder> from its checkpoint, so the
# final folder holds the whole resumed record. RR never writes -aN folders; one found under RR is an error.
# Aisong briefs: RRDIR/<line>-P0nn (final) and RRDIR/<line>-P0nn-segN-copy (evidence); RR-3 and RR-5 may share RRDIR.

SEG = re.compile(r"-seg(\d+)-copy$")
STRAY = re.compile(r"-a\d+$")


def parts(path):
    return [x for x in re.split(r"[\\/]", path) if x]


def seg_copies(folder):
    """Sibling <folder>-segN-copy folders of one final folder (segment evidence only)."""
    folder = os.path.normpath(folder)
    parent, base = os.path.split(folder)
    if not os.path.isdir(parent or "."):
        return []
    pat = re.compile(re.escape(base) + r"-seg\d+-copy$")
    return sorted(os.path.join(parent, d) for d in os.listdir(parent or ".") if pat.match(d))


def stray_folders(root):
    """Any -aN folder at or under root (and -aN siblings of root): an error under section 62."""
    root = os.path.normpath(root)
    out = [d for d, _, _ in os.walk(root) if STRAY.search(os.path.basename(d))]
    parent, base = os.path.split(root)
    if os.path.isdir(parent or "."):
        out += [os.path.join(parent, d) for d in os.listdir(parent or ".") if re.match(re.escape(base) + r"-a\d+$", d)]
    return sorted(out)


def aisong_record(path):
    """Process fields of one aisong result.json (real_validation.cpp cmdAiSong at 3190b5597, :2896-3211)."""
    with open(path, encoding="utf-8") as fh:
        out = json.load(fh)
    wlt, plan, final = out.get("wire_log_totals") or {}, out.get("plan") or {}, out.get("final") or {}
    codes = [c for c in (plan.get("error"), plan.get("failure_code"), out.get("error")) if c]
    return {"file": path,
            "tokens": (wlt.get("input_tokens") or 0) + (wlt.get("output_tokens") or 0),
            "billed": wlt.get("charged_usd") or 0.0, "refused_by_cap": wlt.get("refused_by_cap") or 0,
            "plan_real_path": plan.get("real_path"), "plan_status": plan.get("status"),
            "committed": final.get("committed"), "codes": codes}


def aisong_class(r):
    """G3/G4 for aisong: no token -> refused or cap; plan ok -> usable; otherwise a model outcome unless a cap code.
    G2 over the whole resumed record: the cell reached the model if the final folder or any segment copy has tokens
    (r["reached_tokens"]); the outcome fields are the final folder's."""
    cap = any(c.startswith(CAP_CODES) for c in r["codes"])
    if max(r["tokens"], r.get("reached_tokens", 0)) == 0:
        return "cap" if cap or r["refused_by_cap"] else "refused"
    if r["plan_real_path"] == "ok":
        return "accepted"
    return "cap" if cap else "failed"


def route_outcome(r):
    if r is None or r["plan_real_path"] != "ok":
        return None
    if r["committed"]:
        return "completed"
    return "cap_after_plan" if any(c.startswith(CAP_CODES) for c in r["codes"]) else "route_failed"


def load_aisong(folder, line):
    """{brief: (final record or None, segment copies)} for one aisong line. Brief folders are <line>-P0nn (as written
    by rr.sh, e.g. RR/RR-3-P005) or P0nn inside a folder of that line only; <..>-segN-copy folders are segments."""
    finals, segs, errors = {}, {}, []
    other = [n for n in LINES if n != line]
    for p in sorted(glob.glob(os.path.join(folder, "**", "result.json"), recursive=True)):
        comp = parts(os.path.relpath(os.path.dirname(p), folder))
        if any(c.startswith(o + "-") or c == o for c in comp for o in other):
            continue  # another RR line under the same parent folder
        if any(STRAY.search(c) for c in comp):
            continue  # reported by stray_folders
        ids = set(re.findall(r"P0\d\d", "/".join(comp)))
        if len(ids) != 1:
            continue
        b = ids.pop()
        if b not in PROMPTS:
            errors.append(f"brief {b} outside P001-P030")
            continue
        rec = aisong_record(p)
        if any(SEG.search(c) for c in comp):
            segs.setdefault(b, []).append(rec)
        elif b in finals:
            errors.append(f"{b}: two final folders ({finals[b]['file']}, {p})")
        else:
            finals[b] = rec
    errors += [f"stray -aN folder (RR writes none, section 62): {d}" for d in stray_folders(folder)]
    out = {}
    for b in BRIEFS:
        r, ss = finals.get(b), segs.get(b, [])
        if r is None and ss:
            errors.append(f"{b}: segment copies but no final folder")
        if r is not None:
            r = r | {"reached_tokens": max([r["tokens"]] + [x["tokens"] for x in ss])}
        out[b] = (r, ss)
    return out, errors


# ---------- RR-4 rank (R-5 D1 route) ----------

def read_rank(path):
    """(status, selected) from one `studio lab rank --json` envelope (studio_core.cpp:467-490, ranking.cpp:547-578,
    studio_lab.cpp:491-500). The selection is the first entry of ranking.order with the lowest rank."""
    if not os.path.exists(path):
        return "not_ranked", None
    with open(path, encoding="utf-8") as fh:
        env = json.load(fh)
    if not env.get("ok"):
        return "rank_error:" + ((env.get("error") or {}).get("code") or "?"), None
    res = env.get("result") or {}
    order = (res.get("ranking") or {}).get("order") or []
    if not order:
        return "rank_empty", None
    best = min(order, key=lambda c: c.get("rank", 0))
    member = {m["id"]: m for m in (res.get("pool") or {}).get("members", [])}.get(best["id"], {})
    return "ranked", {"id": best["id"], "file": member.get("file"), "seed": member.get("seed")}


def d_cell(cell_classes, rank_status):
    """D draw 3 per brief (Q9): a ranked selection is ok; with no compiled plan the cell is failed only when all ten
    cells are model outcomes, not_run when none ran, and missing_s0 otherwise."""
    if rank_status == "ranked":
        return "ok"
    outcomes = [c for c in cell_classes if c in ("ok", "failed")]
    if any(c == "ok" for c in cell_classes) and rank_status == "not_ranked":
        return "pending_rank"
    if len(outcomes) == len(cell_classes) == 10:
        return "failed"
    if all(c == "not_run" for c in cell_classes):
        return "not_run"
    return "missing_s0"


# ---------- step 1: lines ----------

def bench_cells(name, paths):
    """paths: the line's folders or cells.jsonl files in run order (RR-1a then RR-1b for RR-1)."""
    kind, arms, seeds, arm, sample_arm, _ = LINES[name]
    finals, superseded = dedupe(name, [r for p in paths for r in read_cells(p)])  # G2 over the whole resumed record
    folders = [p if os.path.isdir(p) else os.path.dirname(p) for p in paths]
    segments = [s for f in folders for s in seg_copies(f)]
    errors = [f"{p}: a -segN-copy folder is segment evidence, not a line (section 62)" for p in folders if SEG.search(os.path.basename(os.path.normpath(p)))]
    errors += [f"stray -aN folder (RR writes none, section 62): {d}" for f in folders for d in stray_folders(f)]
    bad = [list(k) for k, r in finals.items() if r["arm"] not in arms or r["seed"] not in seeds or r["prompt"] not in PROMPTS]
    cells = {}
    for b in BRIEFS:
        for s in seeds:
            r = finals.get((name, sample_arm, b, s))
            cells[(b, s)] = (SAMPLE_CLASS[classify(r)] if r else "not_run", r)
    expected_cells = len(arms) * len(seeds) * 30
    ran = sum(1 for k, r in finals.items() if list(k) not in bad)
    return cells, {"records_ran": ran, "expected": expected_cells, "out_of_protocol": bad,
                   "billing_reruns": len(superseded), "superseded": superseded,
                   "segments": segments, "errors": errors}


def analyse_lines(a):
    bench, ais, ranks = kv(a.bench), kv(a.aisong), kv(a.rank)
    billed, booked = money(a.billed), money(a.booked)
    cut = SPLIT.get(a.cut, a.cut)
    if a.cut == "RR-1a" and "RR-1b" in [s.partition("=")[0] for s in a.bench]:
        res_err = ["RR-1a was stopped by its cap, so the supplement ended; RR-1b given"]
    else:
        res_err = []
    given = [n for n in ORDER if n in bench or n in ais]
    res = {"lines": {}, "samples": [], "rows": [], "errors": res_err, "spend": {}}
    for n in list(bench) + list(ais):
        if n not in LINES or (n in bench) != (LINES[n][0] == "bench"):
            res["errors"].append(f"{n}: not an RR line of this kind")
    if cut and cut not in ORDER:
        res["errors"].append(f"--cut {cut}: not an RR line")
    for n in ORDER:
        if n not in given:
            res["lines"][n] = {"run": False}
            continue
        kind, arms, seeds, arm, sample_arm, nominal = LINES[n]
        info = {"run": True, "arm": arm, "nominal": nominal, "billed_usd": billed.get(n), "booked_usd": booked.get(n)}
        if kind == "bench":
            cells, facts = bench_cells(n, bench[n])
            facts["files"] = bench[n]
            res["errors"] += [f"{n} {e}" for e in facts.pop("errors")]
            info.update(facts)
            if n == "RR-4":
                cells, info["d"] = rr4_cells(cells, ranks.get(n, [None])[-1])
                for b, (c, sel) in cells.items():
                    res["rows"].append({"arm": "D", "brief": b, "sample": "RR-4", "set": "rr", "primary": 0, "cls": c,
                                        "plan": (sel or {}).get("file") or "", "seed": (sel or {}).get("seed") or ""})
            else:
                for (b, s), (c, r) in sorted(cells.items()):
                    res["rows"].append({"arm": arm, "brief": b, "sample": f"{n}/s{s}", "set": "rr", "primary": 0,
                                        "cls": c, "plan": f"mgl/{sample_arm}_{b}_{s}.mgl" if c == "ok" else "", "seed": s})
            counts = [c for c, _ in cells.values()]
        else:
            briefs, errors = load_aisong(ais[n][-1], n)
            res["errors"] += [f"{n} {e}" for e in errors]
            counts, routes, tail = [], {}, []
            for b, (r, recs) in briefs.items():
                c = SAMPLE_CLASS[aisong_class(r)] if r else "not_run"
                counts.append(c)
                ro = route_outcome(r) if c == "ok" else None
                if ro:
                    routes[ro] = routes.get(ro, 0) + 1
                usd = r["billed"] if r else 0.0  # the final folder's wire log covers the resumed record (Q11)
                if usd > TAIL_USD:
                    tail.append({"brief": b, "billed_usd": usd})
                res["rows"].append({"arm": "C", "brief": b, "sample": n, "set": "rr", "primary": 0, "cls": c,
                                    "plan": os.path.dirname(r["file"]) if c == "ok" else "", "seed": 1})
            info.update({"records_ran": sum(1 for r, _ in briefs.values() if r), "expected": 30,
                         "billing_reruns": sum(1 for _, recs in briefs.values() if recs),
                         "segments": [x["file"] for _, recs in briefs.values() for x in recs],
                         "route": routes, "tail_alarm": tail,
                         "result_json_billed_usd": sum(r["billed"] for r, _ in briefs.values() if r),
                         "segment_copies_billed_usd": sum(x["billed"] for _, recs in briefs.values() for x in recs)})
            if n not in billed:  # aisong: result.json wire_log_totals.charged_usd is itself the wire-log sum (section 35)
                info["billed_usd"] = info["result_json_billed_usd"]
        info["cells"] = {c: counts.count(c) for c in CLASSES + ("pending_rank",) if counts.count(c)}
        res["lines"][n] = info
        res["samples"].append({"arm": arm, "nominal": nominal, "line": n, "units": len(counts),
                               "plans_usable": counts.count("ok"), "itt_0": counts.count("failed"),
                               "route_failures": sum(v for k, v in info.get("route", {}).items() if k != "completed"),
                               "missing_s0": counts.count("missing_s0"), "not_run": counts.count("not_run")})
    # cap and cut rule (section 3)
    vals = [res["lines"][n]["billed_usd"] for n in given]
    total = None if any(v is None for v in vals) else sum(vals)
    res["spend"] = {"billed_usd": total, "cap_usd": CAP_USD, "within_cap": None if total is None else total <= CAP_USD + 1e-9,
                    "booked_not_billed_usd": sum(booked.values()) if booked else None}
    if cut in ORDER:
        later = [n for n in ORDER[ORDER.index(cut) + 1:] if n in given]
        if later:
            res["errors"].append(f"{cut} was stopped by its cap, so the supplement ended; later lines given: {later}")
    gaps = [n for n in ORDER[:ORDER.index(given[-1])] if n not in given] if given else []
    if gaps:
        res["errors"].append(f"lines missing before the last given line (cut order): {gaps}")
    return res


def rr4_cells(cells, rank_dir):
    out, d = {}, {"ranked": 0, "statuses": {}}
    for b in BRIEFS:
        classes = [cells[(b, s)][0] for s in range(21, 31)]
        status, sel = read_rank(os.path.join(rank_dir, b, "rank.json")) if rank_dir else ("not_ranked", None)
        c = d_cell(classes, status)
        d["statuses"][status] = d["statuses"].get(status, 0) + 1
        out[b] = (c, sel)
    return out, d


# ---------- step 2: pools (R-5 D1, rulings section 3) ----------

def write_pools(line_dir, out_dir):
    finals, _ = dedupe("RR-4", read_cells(line_dir))
    missing = [("brief", "seed", "cell status")]
    for b in BRIEFS:
        cands = []
        for s in range(21, 31):
            f = os.path.abspath(os.path.join(line_dir, "mgl", f"{DIRECT}_{b}_{s}.mgl"))
            if os.path.exists(f):
                cands.append({"file": f.replace("\\", "/"), "seed": s})
            else:
                r = finals.get(("RR-4", DIRECT, b, s))
                missing.append((b, s, (r.get("status") or code(r)) if r else "not run"))
        os.makedirs(os.path.join(out_dir, b), exist_ok=True)
        with open(os.path.join(out_dir, b, "pool.json"), "w", encoding="utf-8", newline="\n") as fh:
            json.dump({"candidates": cands}, fh, indent=1)
            fh.write("\n")
    with open(os.path.join(out_dir, "missing.csv"), "w", encoding="utf-8", newline="\n") as fh:
        csv.writer(fh, lineterminator="\n").writerows(missing)
    return len(missing) - 1


# ---------- step 3: arms (after offline scoring) ----------

def cell_values(row):
    """ITT, ITT with missing_s0 as 0 (sensitivity), PP, and whether all 5 engine seeds realised (rp031-report step 9).
    Values v1..v5 are the e63 share per engine seed; blank = that seed did not realise; 'null' = no stated attribute."""
    c, vs = row["cls"], [row.get(f"v{i}", "").strip() for i in range(1, 6)]
    if c not in CLASSES:
        raise ValueError(f"unknown cls {c!r} in {row}")
    if "null" in vs:
        return None
    if c == "failed":
        return {"itt": 0.0, "s0": 0.0, "pp": None, "valid": False}
    if c == "missing_s0":
        return {"itt": None, "s0": 0.0, "pp": None, "valid": None}
    if c == "not_run":
        return {"itt": None, "s0": None, "pp": None, "valid": None}
    nums = [float(v) for v in vs if v]
    itt = sum(nums) / 5  # Q6: a seed that did not realise counts 0 under ITT
    return {"itt": itt, "s0": itt, "pp": itt if len(nums) == 5 else None, "valid": len(nums) == 5}


def read_scored(path):
    rows, undefined = [], []
    with open(path, encoding="utf-8", newline="") as fh:
        for row in csv.DictReader(fh):
            v = cell_values(row)
            if v is None:
                undefined.append(row["brief"])
            rows.append(row | {"val": v})
    bad = set(undefined)  # Q7: a brief with no stated attribute has no value in any arm
    return [r for r in rows if r["brief"] not in bad], sorted(bad)


def median(xs):
    return statistics.median(xs) if xs else None


def hodges_lehmann(d):
    return median([(d[i] + d[j]) / 2 for i in range(len(d)) for j in range(i, len(d))]) if d else None


def variance_block(rows, arm, sets, measure):
    per = {}
    for r in rows:
        if r["arm"] == arm and r["set"] in sets:
            per.setdefault(r["brief"], []).append(r["val"])
    ranges, sds, counts, differ = [], [], {}, 0
    for b, vals in per.items():
        xs = [v[measure] for v in vals if v[measure] is not None]
        counts[len(xs)] = counts.get(len(xs), 0) + 1
        valid = {v["valid"] for v in vals if v["valid"] is not None}
        differ += len(valid) > 1
        if len(xs) >= 2:
            ranges.append(max(xs) - min(xs))
            sds.append(statistics.stdev(xs))  # Q3: sample SD (n - 1)
    return {"briefs_with_2plus": len(ranges), "samples_per_brief": dict(sorted(counts.items())),
            "median_range": median(ranges), "median_sd": median(sds), "briefs_validity_differs": differ}


def arm_value(rows, arm, sets, measure, agg, primary_only=False):
    per = {}
    for r in rows:
        if r["arm"] == arm and r["set"] in sets and (not primary_only or r["primary"] == "1"):
            x = r["val"][measure]
            if x is not None:
                per.setdefault(r["brief"], []).append(x)
    f = statistics.mean if agg == "mean" else statistics.median
    return {b: f(xs) for b, xs in per.items()}


def contrast(c_vals, x_vals):
    d = [c_vals[b] - x_vals[b] for b in sorted(set(c_vals) & set(x_vals))]
    return {"n": len(d), "median_diff": median(d), "hl_shift": hodges_lehmann(d),
            "min": min(d) if d else None, "max": max(d) if d else None,
            "positive": sum(x > 0 for x in d), "zero": sum(x == 0 for x in d), "negative": sum(x < 0 for x in d)}


def scenarios(rows):
    sets = {r["set"] for r in rows}
    out = [("RC1", ("rc1",)), ("RC1 + RR", ("rc1", "rr"))]
    if "rc1x" in sets:  # Q1: RC1 samples outside the registered variance set (R-6 C4 tail)
        out += [("RC1 + RC1 extra", ("rc1", "rc1x")), ("RC1 + RC1 extra + RR", ("rc1", "rc1x", "rr"))]
    return out


def analyse_arms(cells_csv, agg):
    rows, undefined = read_scored(cells_csv)
    res = {"undefined_briefs": undefined, "brief_agg": agg, "variance": [], "contrasts": []}
    for label, sets in scenarios(rows):
        for arm in "ABCD":
            for m in ("itt", "pp", "s0"):
                res["variance"].append({"scenario": label, "arm": arm, "measure": m} | variance_block(rows, arm, sets, m))
    for label, sets, prim in [("registered cells (cross-check only)", ("rc1",), True)] + [(l, s, False) for l, s in scenarios(rows)]:
        for m in ("itt", "pp"):
            c = arm_value(rows, "C", sets, m, agg, prim)
            for x in "ABD":
                res["contrasts"].append({"scenario": label, "measure": m, "contrast": f"C - {x}"}
                                        | contrast(c, arm_value(rows, x, sets, m, agg, prim)))
    return res


# ---------- markdown ----------

def f(x):
    return "n/a" if x is None else f"{x:.6f}" if isinstance(x, float) else str(x)


def table(head, rows):
    return "\n".join(["| " + " | ".join(head) + " |", "|" + "---|" * len(head)] +
                     ["| " + " | ".join(f(r.get(h)) for h in head) + " |" for r in rows]) + "\n"


def md_lines(r):
    out = ["# RR lines: process facts and arm-sample cell map (exploratory, descriptive)\n\n",
           "RR-T4. Arm sample counts (G2 dedupe, G3/G4 classes; missing_s0 = refused or cap mid-cell, not_run = never "
           "started).\n\n", table(["arm", "nominal", "line", "units", "plans_usable", "itt_0", "route_failures",
                                   "missing_s0", "not_run"], r["samples"]), "\nPer line\n\n"]
    rows = [{"line": n, "run": i["run"], "records_ran": i.get("records_ran"), "expected": i.get("expected"),
             "billing_reruns": i.get("billing_reruns"), "billed_usd": i.get("billed_usd"), "booked_usd": i.get("booked_usd"),
             "cells": json.dumps(i.get("cells")) if i["run"] else None} for n, i in r["lines"].items()]
    out.append(table(["line", "run", "records_ran", "expected", "billing_reruns", "billed_usd", "booked_usd", "cells"], rows))
    s = r["spend"]
    out.append(f"\nSupplement billed USD {f(s['billed_usd'])} of cap {s['cap_usd']:.2f}; within cap: {f(s['within_cap'])}; "
               f"booked not billed: {f(s['booked_not_billed_usd'])}.\n")
    for n, i in r["lines"].items():
        if i.get("route"):
            out.append(f"\n{n} route after a usable plan: {json.dumps(i['route'])}.")
        if i.get("tail_alarm"):
            out.append(f"\n{n} briefs over the {TAIL_USD:.2f} USD tail alarm: {json.dumps(i['tail_alarm'])}.")
        if i.get("d"):
            out.append(f"\n{n} rank statuses: {json.dumps(i['d']['statuses'])}.")
        if i.get("segments"):
            out.append(f"\n{n} segment copies (evidence only, not attempts or samples): {len(i['segments'])}: "
                       f"{[os.path.basename(os.path.dirname(x)) if x.endswith('result.json') else os.path.basename(x) for x in i['segments']]}.")
        if i.get("out_of_protocol"):
            out.append(f"\n{n} out-of-protocol records (dropped): {i['out_of_protocol']}.")
    out.append("\n\nErrors: " + ("; ".join(r["errors"]) if r["errors"] else "none") + "\n")
    return "".join(out)


def md_arms(r):
    out = ["# RR arm samples: sensitivity rows beside RC1 (exploratory, descriptive; no tests, no p values)\n\n",
           f"Undefined briefs (no stated attribute): {r['undefined_briefs'] or 'none'}. Per-brief arm value over "
           f"several samples: {r['brief_agg']}.\n\nRR-T5. Variance statistic (per-brief range and sample SD, medians "
           "over briefs with at least 2 values). Measures: itt (failed = 0), pp (all 5 seeds realised), s0 (itt with "
           "refused/cap cells as 0).\n\n",
           table(["scenario", "arm", "measure", "briefs_with_2plus", "median_range", "median_sd",
                  "briefs_validity_differs"], r["variance"]),
           "\nRR-T6. Arm contrasts C - X, per brief, recomputed descriptively (beside RC1's own registered values).\n\n",
           table(["scenario", "measure", "contrast", "n", "median_diff", "hl_shift", "min", "max", "positive", "zero",
                  "negative"], r["contrasts"])]
    return "".join(out)


def write(res, md, a):
    with open(a.json, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(res, fh, indent=1)
        fh.write("\n")
    with open(a.md, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(md(res))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="step", required=True)
    p = sub.add_parser("lines")
    for o in ("--bench", "--aisong", "--rank", "--billed", "--booked"):
        p.add_argument(o, action="append", default=[], help="NAME=VALUE, repeatable; RR-1a and RR-1b count as RR-1")
    p.add_argument("--cut", help="the line stopped by its cap, if any")
    p.add_argument("--cells-out")
    p.add_argument("--md", required=True)
    p.add_argument("--json", required=True)
    p = sub.add_parser("pools")
    p.add_argument("--line", required=True, help="RR-4=DIR")
    p.add_argument("--out", required=True)
    p = sub.add_parser("arms")
    p.add_argument("--cells", required=True)
    p.add_argument("--brief-agg", choices=("mean", "median"), default="mean")
    p.add_argument("--md", required=True)
    p.add_argument("--json", required=True)
    a = ap.parse_args(argv)
    if a.step == "pools":
        return write_pools(a.line.partition("=")[2], a.out)
    if a.step == "arms":
        res = analyse_arms(a.cells, a.brief_agg)
        write(res, md_arms, a)
        return res
    res = analyse_lines(a)
    if a.cells_out:
        with open(a.cells_out, "w", encoding="utf-8", newline="") as fh:
            w = csv.DictWriter(fh, ["arm", "brief", "sample", "set", "primary", "cls", "plan", "seed",
                                    "v1", "v2", "v3", "v4", "v5"], lineterminator="\n")
            w.writeheader()
            w.writerows(res["rows"])
    write(res, md_lines, a)
    return res


if __name__ == "__main__":
    main()
