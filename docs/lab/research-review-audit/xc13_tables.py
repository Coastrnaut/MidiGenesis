"""XC-13: the RP-031 tables that stored outputs can fill. Prints Markdown. Read-only; runs no product binary.

    python -I xc13_tables.py C:/GIT/MidiGenesis-out
    python -I xc13_tables.py --check        (hand-worked test of the statistics)

Reads process fields only (status, error code, requests, repairs, tokens, USD, times, plan status). It reads no prompt,
no answer, no music metric and no adherence value.
"""
import json
import re
import sys
from collections import Counter
from datetime import datetime
from decimal import ROUND_HALF_UP, Decimal
from itertools import product
from pathlib import Path
from statistics import median

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts" / "experiments"))
import stats  # the checked twin of `studio stats`

BRIEFS = [f"P{i:03d}" for i in range(1, 31)]
A, B = "claude-direct-mgl", "claude-tools"


# ---- reading ----

def lines(path):
    return [json.loads(x) for x in path.read_text(encoding="utf-8").splitlines() if x.strip()]


def wire_cell(wire):
    """Cost, tokens and time of one cell from its (dispatch, result) pairs."""
    results = [r for _, r in wire]
    when = [datetime.fromisoformat(x["utc"].replace("Z", "+00:00")) for pair in wire for x in pair]
    return {"usd": sum(r["charged_usd"] for r in results), "in": sum(r["input_tokens"] for r in results),
            "out": sum(r["output_tokens"] for r in results),
            "read": sum(r["cache_read_tokens"] for r in results),
            "write": sum(r["cache_creation_tokens"] for r in results),
            "calls": len(results), "tools": sum(r["tool_calls"] for r in results),
            "offered": any(d["tools_offered"] for d, _ in wire),
            "wall": (max(when) - min(when)).total_seconds()}


def wire_pairs(folder):
    log = lines(folder / "wire.jsonl")
    results = {x["id"]: x for x in log if x["event"] == "result"}
    return [(x, results[x["id"]]) for x in log if x["event"] == "dispatch"]


def bench(*folders):
    """{(arm, brief, seed): cell}. A later folder repeats earlier cells from a checkpoint; each is taken once, from the
    folder that sent it. Wire rows are matched to cells in order by request count, and the token sums must agree."""
    cells = {}
    for folder in folders:
        pairs = wire_pairs(folder)
        for c in lines(folder / "cells.jsonl"):
            key = (c["arm"], c["prompt"], c["seed"])
            if key in cells:
                continue
            mine, pairs = pairs[:c["requests"]], pairs[c["requests"]:]
            cell = wire_cell(mine)
            assert (cell["in"], cell["out"]) == (c["input_tokens"], c["output_tokens"]), (folder, key)
            code = re.search(r"\b(mgl|lint)\.[a-z_.]+", c.get("error", ""))
            cell.update(ok=c["status"] == "ok", repairs=c["repairs"], code=code.group(0) if code else c.get("error", ""))
            cells[key] = cell
        assert not pairs, f"{folder}: unmatched requests"
    return cells


def aisong(folder):
    r = json.loads((folder / "result.json").read_text(encoding="utf-8"))
    cell = wire_cell(wire_pairs(folder))
    plan = r["plan"]
    assert plan["status"] in ("proposed", "refused") and not plan["offline_fallback_used"], folder
    roles = [x for _, x in wire_pairs(folder)][plan["provenance"]["attempts"]:]
    cell.update(ok=plan["status"] == "proposed", repairs=plan["provenance"]["repairTurns"],
                code=" ".join(sorted({x.split(" ")[0] for x in plan["reasons"]})), roles=len(roles),
                not_ok=sum(not x["ok"] for x in roles),
                trunc=sum(not x["ok"] or x["stop_reason"] == "max_tokens" for x in roles))
    return cell


def by_brief(cells, arm, seed):
    return {p: cells[(arm, p, seed)] for p in BRIEFS if (arm, p, seed) in cells}


def ten_plans(cells, seeds):
    """Arm D: one cell per brief made of its k = 10 one-shot plans."""
    out = {}
    for p in BRIEFS:
        ten = [cells[(A, p, s)] for s in seeds]
        total = {k: sum(c[k] for c in ten) for k in ("usd", "in", "out", "read", "write", "calls", "tools", "repairs", "wall")}
        out[p] = {**total, "ok": any(c["ok"] for c in ten), "plans": sum(c["ok"] for c in ten), "offered": False,
                  "code": ""}
    return out


# ---- tables ----

def show(value, digits):
    """Round half away from zero (fill rule X-1), after removing float noise."""
    return str(Decimal(str(round(value, 9))).quantize(Decimal(1).scaleb(-digits), ROUND_HALF_UP))


def row(*cells):
    print("| " + " | ".join(str(c) for c in cells) + " |")


def cost_row(name, cells):
    c = [x for x in cells if x["in"] + x["out"] > 0]  # cells that reached the model (fill rule m-1)
    mid = {k: median(x[k] for x in c) for k in ("usd", "in", "out", "read", "write", "calls", "repairs", "wall")}
    whole = lambda k: show(mid[k], 1).removesuffix(".0")
    offered, used = sum(x["offered"] for x in c), sum(x["tools"] > 0 for x in c)
    usd = [x["usd"] for x in c]
    row(name, len(c), show(mid["usd"], 4), f"{show(min(usd), 4)} to {show(max(usd), 4)}", whole("in"), whole("out"),
        f"{whole('read')} / {whole('write')}", whole("calls"), whole("repairs"), show(mid["wall"], 0),
        f"{used} of {offered} ({show(used / offered, 3)})" if offered else "n/a")


def codes(cells):
    return ", ".join(f"{k} {n}" for k, n in Counter(c["code"] for c in cells if not c["ok"]).most_common()) or "none"


def validity_row(name, cells):
    c = list(cells)
    ok = sum(x["ok"] for x in c)
    row(name, len(c), ok, len(c) - ok, codes(c))


def paired_validity(name, left, right):
    """Counts only: the protocol lists validity as descriptive, so there is no test and no interval."""
    n = Counter((left[p]["ok"], right[p]["ok"]) for p in BRIEFS if p in left and p in right)
    total = sum(n.values())
    diff = (n[True, False] - n[False, True]) / total
    row(name, total, n[True, True], n[True, False], n[False, True], n[False, False], f"{diff:+.3f}")


def registered(diffs):
    """The registered analysis of one comparison (differences C - X). Needs adherence values, so nothing calls it yet."""
    w, hl = stats.wilcoxon_signed_rank(diffs), stats.hodges_lehmann(diffs)
    return {"n": w["pairs"], "zeros": w["zeros"], "W+": w["w_plus"], "p_greater": w["p_greater"],
            "hl": hl["estimate"], "interval": hl["interval"]}


def check():
    """Small cases worked by hand in xc13-tables.md; also an independent listing of every sign pattern or resample."""
    diffs = [0.0, 1 / 3, 1 / 3, -1 / 3, 2 / 3, 1.0]
    ranks = [2, 2, 2, 4, 5]
    by_hand = sum(sum(r for r, s in zip(ranks, signs) if s) >= 13 for signs in product([0, 1], repeat=5)) / 32
    r = registered(diffs)
    print("Wilcoxon:", r["n"], "pairs,", r["zeros"], "zero, W+", r["W+"], "p", r["p_greater"], "listed", by_hand)
    assert (r["n"], r["zeros"], r["W+"], r["p_greater"], by_hand) == (6, 1, 13.0, 0.125, 0.125)
    r = registered([1.0, 2.0, 6.0])
    walsh = lambda d: median((d[i] + d[j]) / 2 for i in range(3) for j in range(i, 3))
    listed = Counter(walsh(d) for d in product([1.0, 2.0, 6.0], repeat=3))
    print("Hodges-Lehmann:", r["hl"], "interval", r["interval"], "lowest and highest resample, each 1 of 27:",
          min(listed), listed[min(listed)], max(listed), listed[max(listed)])
    assert r["hl"] == walsh([1.0, 2.0, 6.0]) == 2.75 and list(r["interval"]) == [1.0, 6.0]
    adjusted = [round(x["adjusted_p"], 12) for x in stats.holm([("CA", 0.01), ("CB", 0.04), ("CD", 0.03)])]
    print("Holm of 0.01, 0.04, 0.03:", adjusted)
    assert adjusted == [0.03, 0.06, 0.06]


def main(out):
    s1, s2, supp = out / "rp031/stage1", out / "rp031/stage2", out / "rc1-supp"
    ab = bench(s1 / "02-ab", *(s2 / f"b{i}-ab" for i in range(2, 6)))
    d = bench(s1 / "03-d", *(s2 / f"b{i}-d" for i in range(2, 6)))
    var = bench(s2 / "var-a")
    a, b, dd = by_brief(ab, A, 1), by_brief(ab, B, 1), ten_plans(d, range(1, 11))
    c = {p: aisong((s1 / f"04-c-{p}") if p <= "P006" else (s2 / f"c-{p}")) for p in BRIEFS}
    c2 = {p: aisong(s2 / f"c2-{p}") for p in BRIEFS}
    arms = [("A", a.values()), ("B", b.values()), ("C", c.values()), ("D (per brief, 10 plans)", dd.values()),
            ("C2", c2.values()), ("var-A", var.values())]

    print("## T1")
    for name, cells in arms:
        cost_row(name, cells)
    print("total USD", round(sum(x["usd"] for _, cells in arms for x in cells), 6))
    print("## T2")
    for name, cells in arms:
        validity_row(name, cells)
    print("D single plans:", sum(x["ok"] for x in d.values()), "of", len(d), codes(d.values()))
    print("D plans per brief:", sorted(Counter(x["plans"] for x in dd.values()).items()))
    print("## Paired plan validity")
    for name, other in (("C vs A", a), ("C vs B", b), ("C vs D", dd)):
        paired_validity(name, c, other)
    print("## T5:", sum(c[p]["ok"] and c2[p]["ok"] for p in BRIEFS), "briefs with a plan in both samples")
    paired_validity("C2 vs C", c2, c)
    four = {p: [a[p]["ok"]] + [var[(A, p, s)]["ok"] for s in (2, 3, 4)] for p in BRIEFS}
    print("## T6: plans per brief over 4 samples", sorted(Counter(map(sum, four.values())).items()),
          "validity differs in", sum(0 < sum(v) < 4 for v in four.values()))
    print("## T7")
    for p in BRIEFS:
        mark = [("w" if x[p]["ok"] else "0") for x in (a, b, c, dd)]
        fails = [f"{n}: {x[p]['code'] or 'no valid plan of 10'}" for n, x in
                 (("A", a), ("C", c), ("D", dd), ("C2", c2)) if not x[p]["ok"]]
        row(p, *mark, "w", "w" if c2[p]["ok"] else "0", ", ".join("w" if v else "0" for v in four[p]),
            f"{c[p]['trunc']} ({c[p]['not_ok']})", f"{c2[p]['trunc']} ({c2[p]['not_ok']})", "; ".join(fails))
    for name, x in (("C", c), ("C2", c2)):
        print(name, "role results", sum(v["roles"] for v in x.values()), "truncated or not ok",
              sum(v["trunc"] for v in x.values()), "not ok", sum(v["not_ok"] for v in x.values()),
              "cells with one:", sum(v["trunc"] > 0 for v in x.values()), sum(v["not_ok"] > 0 for v in x.values()))

    print("## Supplement (descriptive)")
    r1 = bench(supp / "R1-B2B4")
    low, high = bench(supp / "R2-A-low"), bench(supp / "R2-A-high-n6", supp / "R2-A-high")
    d2 = bench(supp / "R5-D2")
    dd2 = ten_plans(d2, range(11, 21))
    song = lambda name, n=30: {p: aisong(supp / f"{name}-{p}") for p in BRIEFS[:n]}
    c3, clow, chigh, c4 = song("R3-C3"), song("R4-Clow"), song("R4-Chigh"), song("R6-C4", 15)
    alow, ahigh = by_brief(low, A, 1), by_brief(high, A, 1)
    blocks = [("R-1 B, samples 2-4", r1.values()), ("R-2 A low", alow.values()), ("R-2 A high", ahigh.values()),
              ("R-3 C, sample 3", c3.values()), ("R-4 C low", clow.values()), ("R-4 C high", chigh.values()),
              ("R-5 D, draw 2 (per brief)", dd2.values()), ("R-6 C, sample 4", c4.values())]
    for name, cells in blocks:
        cost_row(name, cells)
    print("total USD", round(sum(x["usd"] for _, cells in blocks for x in cells), 6))
    for name, cells in blocks:
        validity_row(name, cells)
    print("R-5 single plans:", sum(x["ok"] for x in d2.values()), "of", len(d2), codes(d2.values()))
    for name, x in (("C3", c3), ("C low", clow), ("C high", chigh), ("C4", c4)):
        print(name, "role results", sum(v["roles"] for v in x.values()), "truncated or not ok",
              sum(v["trunc"] for v in x.values()), "not ok", sum(v["not_ok"] for v in x.values()))
    for name, x, y in (("A low vs medium", alow, a), ("A high vs medium", ahigh, a), ("C low vs medium", clow, c),
                       ("C high vs medium", chigh, c), ("C3 vs C", c3, c), ("C4 vs C", c4, c), ("D2 vs D", dd2, dd)):
        paired_validity(name, x, y)


if __name__ == "__main__":
    check() if sys.argv[1:] == ["--check"] else main(Path(sys.argv[1]))
