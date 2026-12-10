"""Synthetic RR fixtures with planted answers for test_rr_samples.py. Nothing here comes from a run.

  python -I -B make_fixtures.py OUTDIR   writes OUTDIR/lines/... (RR-1..RR-5, RR-4 rank) and OUTDIR/arms.csv

The planted answers are the PLANTED dict below; the tests check the script against them.
"""
import csv
import json
import os
import sys

BRIEFS = ["P%03d" % i for i in range(1, 31)]
TOOLS, DIRECT = "claude-tools", "claude-direct-mgl"

PLANTED = {
    # RR-1 direct = A samples: P001 s31 billing refusal rerun ok (G2); P002 s31 invalid plan; P003 s32 budget stop after
    # tokens (G4); P004 s32 never written (not run); P005 s31 0-token refusal, not rerun (G3).
    "A": {"units": 60, "plans_usable": 56, "itt_0": 1, "missing_s0": 2, "not_run": 1, "route_failures": 0},
    "RR-1 billing_reruns": 1,
    # RR-2 = B: P010 s31 tool.loop_limit; one out-of-protocol record (seed 33) dropped.
    "B": {"units": 60, "plans_usable": 59, "itt_0": 1, "missing_s0": 0, "not_run": 0},
    "RR-2 out_of_protocol": 1,
    # RR-4 = D draw 3: P001 ten invalid plans (failed); P002 no record (not run); P003 nine invalid + one refused
    # (missing_s0); P004 ok at 21 and 22, rank picks 22; P005 ok at 21 but no rank.json (pending_rank); others ok at 21.
    "D": {"units": 30, "plans_usable": 26, "itt_0": 1, "missing_s0": 1, "not_run": 1},
    "D pending_rank": 1, "D P004 seed": 22,
    # RR-3 = C4: P001 plan refused after tokens (failed); P002 0-token refusal copied to -seg1-copy, final folder ok; P003 route failed after the
    # plan; P004 cap stop after the plan; P005 0-token refusal (missing_s0); P006 absent; P007 billed 7.50 (tail alarm).
    "RR-3": {"units": 30, "plans_usable": 27, "itt_0": 1, "missing_s0": 1, "not_run": 1, "route_failures": 2},
    "RR-3 route": {"completed": 25, "route_failed": 1, "cap_after_plan": 1},
    "RR-3 billed": 21.0, "RR-3 billing_reruns": 1, "RR-3 segments": 1, "RR-1 segments": 1, "RR-3 tail": ["P007"],
    "RR-5": {"units": 30, "plans_usable": 30}, "RR-5 billed": 12.0,
    "billed given": {"RR-1": 30.0, "RR-2": 8.0, "RR-4": 20.0}, "total billed": 91.0,
}


def cell(arm, prompt, seed, status="ok", error="", inp=1000, out=500):
    return {"arm": arm, "prompt": prompt, "seed": seed, "status": status, "error": error, "repairs": 0, "requests": 1,
            "tool_calls": 0, "usd": 0.1, "input_tokens": inp, "output_tokens": out}


def write_jsonl(path, recs):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        for r in recs:
            fh.write(json.dumps(r) + "\n")


def write_json(path, obj):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(obj, fh)


def rr1(d):
    recs = []
    for b in BRIEFS:
        for s in (31, 32):
            recs.append(cell(TOOLS, b, s))
            if (b, s) == ("P001", 31):
                recs.append(cell(DIRECT, b, s, "failed", "provider.http_400: credit balance is too low", 0, 0))
                recs.append(cell(DIRECT, b, s))
            elif (b, s) == ("P002", 31):
                recs.append(cell(DIRECT, b, s, "failed", "bench.real.invalid_plan: mgl.parse.syntax"))
            elif (b, s) == ("P003", 32):
                recs.append(cell(DIRECT, b, s, "failed", "budget.cost: cap reached"))
            elif (b, s) == ("P005", 31):
                recs.append(cell(DIRECT, b, s, "failed", "provider.http_400: usage limit", 0, 0))
            elif (b, s) != ("P004", 32):
                recs.append(cell(DIRECT, b, s))
    write_jsonl(os.path.join(d, "cells.jsonl"), recs)


def rr1_split(src, a_dir, b_dir):
    """Rulings section 52: the same RR-1 cells written as RR-1a (seed 31) and RR-1b (seed 32)."""
    with open(os.path.join(src, "cells.jsonl"), encoding="utf-8") as fh:
        recs = [json.loads(x) for x in fh if x.strip()]
    write_jsonl(os.path.join(a_dir, "cells.jsonl"), [r for r in recs if r["seed"] == 31])
    write_jsonl(os.path.join(b_dir, "cells.jsonl"), [r for r in recs if r["seed"] == 32])


def rr2(d):
    recs = [cell(TOOLS, b, s, *(("failed", "tool.loop_limit") if (b, s) == ("P010", 31) else ()))
            for b in BRIEFS for s in (31, 32)]
    write_jsonl(os.path.join(d, "cells.jsonl"), recs + [cell(TOOLS, "P011", 33)])


def rank_env(ok_seeds, best):
    members = [{"id": f"seed-{s}-{DIRECT}_x_{s}.mgl", "file": f"{DIRECT}_x_{s}.mgl", "seed": s} for s in ok_seeds]
    order = [{"id": m["id"], "rank": 1 if m["seed"] == best else 2} for m in members]
    order.sort(key=lambda o: o["rank"])
    return {"ok": True, "result": {"ranker": "composite", "ranking": {"order": order}, "pool": {"members": members}}}


def rr4(d, rank_dir):
    recs, bad = [], "bench.real.invalid_plan: mgl.compile.range"
    for b in BRIEFS:
        if b == "P002":
            continue
        ok = {"P001": (), "P003": (), "P004": (21, 22)}.get(b, (21,))
        for s in range(21, 31):
            if b == "P003" and s == 30:
                recs.append(cell(DIRECT, b, s, "failed", "provider.http_400: credit balance is too low", 0, 0))
            elif s in ok:
                recs.append(cell(DIRECT, b, s))
                os.makedirs(os.path.join(d, "mgl"), exist_ok=True)
                with open(os.path.join(d, "mgl", f"{DIRECT}_{b}_{s}.mgl"), "w", encoding="utf-8") as fh:
                    fh.write("song x\n")
            else:
                recs.append(cell(DIRECT, b, s, "failed", bad))
        if b in ("P001", "P003"):
            write_json(os.path.join(rank_dir, b, "rank.json"),
                       {"ok": False, "error": {"code": "studio.validation.lab.pool_file"}})
        elif b != "P005":
            write_json(os.path.join(rank_dir, b, "rank.json"), rank_env(ok, 22 if b == "P004" else 21))
    write_jsonl(os.path.join(d, "cells.jsonl"), recs)
    write_json(os.path.join(rank_dir, "P002", "rank.json"), {"ok": False, "error": {"code": "studio.validation.lab.pool_file"}})


def aisong_result(tokens=3000, usd=0.5, plan="ok", status="proposed", committed=True, error=None, plan_error=None):
    out = {"command": "aisong", "plan": {"status": status, "real_path": plan},
           "wire_log_totals": {"input_tokens": tokens // 2, "output_tokens": tokens - tokens // 2, "charged_usd": usd,
                               "refused_by_cap": 0}}
    if plan_error:
        out["plan"]["error"] = plan_error
    if plan == "ok":
        out["final"] = {"committed": committed}
    if error:
        out["error"] = error
    return out


def rr3(d):
    special = {
        "P001": [("P001", aisong_result(plan="failed", status="refused"))],
        # section 62: attempt 1 copied to RR-3-P002-seg1-copy, then resumed in RR-3-P002 (the final folder)
        "P002": [("P002-seg1-copy", aisong_result(0, 0.0, "failed", "error", plan_error="provider.http_400")),
                 ("P002", aisong_result())],
        "P003": [("P003", aisong_result(committed=False, error="generation: session failed"))],
        "P004": [("P004", aisong_result(committed=False, error="real.cap: line cap reached"))],
        "P005": [("P005", aisong_result(0, 0.0, "failed", "error", plan_error="provider.http_400"))],
        "P006": [],
        "P007": [("P007", aisong_result(usd=7.5))],
    }
    for b in BRIEFS:
        for folder, res in special.get(b, [(b, aisong_result())]):
            write_json(os.path.join(d, "RR-3-" + folder, "result.json"), res)


def stray(d):
    """A -aN folder under RR (section 62: RR writes none) beside one ordinary brief."""
    write_json(os.path.join(d, "RR-3-P001", "result.json"), aisong_result())
    write_json(os.path.join(d, "RR-3-P001-a2", "result.json"), aisong_result())


def rr5(d):
    for b in BRIEFS:
        write_json(os.path.join(d, "RR-5-" + b, "result.json"), aisong_result(usd=0.4))


# Arms CSV: arm, brief, sample, set, primary, cls, v1..v5 (blank seed = not realised; 'null' = no stated attribute)
ARMS = [
    ("A", "P001", "A1", "rc1", 1, "ok", [0.5] * 5), ("A", "P001", "A2", "rc1", 0, "ok", [1.0] * 5),
    ("A", "P001", "RR-1/s31", "rr", 0, "ok", [0.0] * 5),
    ("A", "P002", "A1", "rc1", 1, "ok", [0.25] * 5), ("A", "P002", "A2", "rc1", 0, "ok", [0.25] * 5),
    ("A", "P002", "RR-1/s31", "rr", 0, "missing_s0", []),
    ("A", "P003", "A1", "rc1", 1, "failed", []), ("A", "P003", "A2", "rc1", 0, "ok", [0.5] * 5),
    ("A", "P003", "RR-1/s31", "rr", 0, "ok", [1.0] * 5),
    ("B", "P001", "B1", "rc1", 1, "ok", [0.5] * 5), ("B", "P002", "B1", "rc1", 1, "ok", [0.5] * 5),
    ("B", "P003", "B1", "rc1", 1, "ok", [0.5] * 5),
    ("C", "P001", "C1", "rc1", 1, "ok", [1.0] * 5), ("C", "P002", "C1", "rc1", 1, "ok", [1.0, 1.0, 1.0, 1.0, ""]),
    ("C", "P003", "C1", "rc1", 1, "ok", [0.5] * 5),
    ("C", "P001", "RR-3", "rr", 0, "ok", [0.5] * 5), ("C", "P002", "RR-3", "rr", 0, "ok", [1.0] * 5),
    ("C", "P003", "RR-3", "rr", 0, "not_run", []),
    ("C", "P001", "C4-R6", "rc1x", 0, "ok", [0.0] * 5),
    ("D", "P001", "D1", "rc1", 1, "ok", [0.25] * 5), ("D", "P002", "D1", "rc1", 1, "ok", [1.0] * 5),
    ("D", "P003", "D1", "rc1", 1, "ok", [0.5] * 5),
    ("C", "P004", "C1", "rc1", 1, "ok", ["null"] * 5), ("A", "P004", "A1", "rc1", 1, "ok", [1.0] * 5),
]
PLANTED_ARMS = {
    "undefined": ["P004"],
    # stdev of two values a, b = |a - b| / sqrt(2)
    ("RC1", "A", "itt"): {"median_range": 0.5, "median_sd": 0.5 / 2 ** 0.5, "briefs_validity_differs": 1},
    ("RC1 + RR", "A", "itt"): {"median_range": 1.0, "median_sd": 0.5},
    ("RC1 + RR", "A", "s0"): {"median_range": 1.0, "median_sd": 0.5},
    ("RC1", "A", "pp"): {"median_range": 0.25, "briefs_with_2plus": 2},
    ("RC1 + RC1 extra", "C", "itt"): {"median_range": 1.0, "briefs_with_2plus": 1},
    ("registered cells (cross-check only)", "itt", "C - A"): {"n": 3, "median_diff": 0.5, "hl_shift": 0.5125},
    ("registered cells (cross-check only)", "itt", "C - D"): {"n": 3, "median_diff": 0.0, "positive": 1, "zero": 1,
                                                               "negative": 1},
    ("RC1 + RR", "itt", "C - A"): {"n": 3, "median_diff": 0.25},
}


def arms_csv(path):
    with open(path, "w", encoding="utf-8", newline="") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(["arm", "brief", "sample", "set", "primary", "cls", "v1", "v2", "v3", "v4", "v5"])
        for arm, b, s, st, p, c, v in ARMS:
            w.writerow([arm, b, s, st, p, c] + [str(x) for x in v] + [""] * (5 - len(v)))


def make(root):
    lines = os.path.join(root, "lines")
    rr1(os.path.join(lines, "RR-1"))
    rr1_split(os.path.join(lines, "RR-1"), os.path.join(lines, "RR-1a"), os.path.join(lines, "RR-1b"))
    rr2(os.path.join(lines, "RR-2"))
    rr3(os.path.join(lines, "RR"))  # rr.sh layout: RR/RR-3-P0nn and RR/RR-5-P0nn under one parent
    rr4(os.path.join(lines, "RR-4"), os.path.join(lines, "RR-4-rank"))
    rr5(os.path.join(lines, "RR"))
    stray(os.path.join(lines, "stray", "RR"))
    # a bench segment copy beside RR-1b (evidence only)
    write_jsonl(os.path.join(lines, "RR-1b-seg1-copy", "cells.jsonl"), [cell(DIRECT, "P001", 32)])
    arms_csv(os.path.join(root, "arms.csv"))
    return root


if __name__ == "__main__":
    make(sys.argv[1])
