"""Write the synthetic b95 fixtures under fixtures/ (python -I make_fixtures.py). No run output is read.

Every row is invented: model "synthetic-fixture", status "synthetic", zero tokens. Brief ids B01..B20 are placeholders.
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "fixtures")
PROMPTS = ["P%03d" % i for i in range(1, 31)]
TOOLS, DIRECT = "claude-tools", "claude-direct-mgl"


def cell(arm, prompt, seed):
    return {"arm": arm, "prompt": prompt, "seed": seed, "status": "synthetic", "requests": 1, "repairs": 0,
            "tool_calls": 0, "usd": 0.0, "real": True, "mock": False, "model": "synthetic-fixture",
            "stop_reasons": ["end_turn"], "input_tokens": 0, "output_tokens": 0}


def write(name, rows):
    path = os.path.join(OUT, name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for r in rows:
            f.write(json.dumps(r) + "\n")


def bench(arms, seeds):
    return [cell(a, p, s) for p in PROMPTS for s in seeds for a in arms]


def write_t1b():
    """One good T1b line and one file per fault the T1b checker must find."""
    tools = TOOLS
    l2 = bench([tools], [4])
    write("t1b/L2-good/cells.jsonl", l2)
    write("t1b/L2-dup/cells.jsonl", l2 + [l2[5]])
    write("t1b/L2-cut/cells.jsonl", l2[:20])
    write("t1b/L2-cut/notrun.jsonl", [{"arm": tools, "prompt": p, "seed": 4, "reason": "not run (budget)"} for p in PROMPTS[20:]])
    write("t1b/L2-cut/notrun-lock.jsonl", [{"arm": tools, "prompt": p, "seed": 4, "reason": "blocked (run lock), retry when free"} for p in PROMPTS[20:]])
    write("t1b/L2-wrongseed/cells.jsonl", bench([tools], [5]))
    bad = [dict(r) for r in l2]
    del bad[3]["tool_calls"]
    bad[4]["requests"] = "1"
    write("t1b/L2-badfields/cells.jsonl", bad)
    mock = [dict(r) for r in l2]
    mock[0]["mock"] = True
    write("t1b/L2-mock/cells.jsonl", mock)
    write("t1b/L2-seg1-copy/cells.jsonl", l2[:10])


def write_rr():
    """The four RR lines, plus a short line, a copied folder and a line with a wrong arm."""
    direct, tools = DIRECT, TOOLS
    write("rr/RR-1a/cells.jsonl", bench([direct, tools], [31]))
    write("rr/RR-1b/cells.jsonl", bench([direct, tools], [32]))
    write("rr/RR-1b-short/cells.jsonl", bench([direct, tools], [32])[:-1])
    write("rr/RR-1b-short/notrun.jsonl", [{"arm": tools, "prompt": "P030", "seed": 32, "reason": "not run (cap)"}])
    write("rr/RR-1b-seg1-copy/cells.jsonl", bench([direct, tools], [32]))
    write("rr/RR-2/cells.jsonl", bench([tools], [31, 32]))
    write("rr/RR-4/cells.jsonl", bench([direct], list(range(21, 31))))
    write("rr/RR-4-extra-arm/cells.jsonl", bench([direct], list(range(21, 31))) + [cell(tools, "P001", 21)])


def o_files():
    """The good rows of protocol O: arm F (40 rows) and arms O and O-min (80 rows, the first arm alternating)."""
    briefs = ["B%02d" % i for i in range(1, 21)]
    f_rows = [{"arm": "F", "brief": b, "seed": s, "state": "ran", "rc": 0, "missing_reason": None,
               "folder": "M3/%s_s%d" % (b, s), "billed_usd": None} for b in briefs for s in (4, 5)]
    o_rows, n = [], 0
    for b in briefs:
        for s in (4, 5):
            pair = ["O", "O-min"] if (n // 2) % 2 == 0 else ["O-min", "O"]
            for pos, arm in zip(("first", "second"), pair):
                n += 1
                o_rows.append({"row": n, "arm": arm, "brief": b, "seed": s, "position": pos, "state": "ran",
                               "rc": 0, "missing_reason": None, "folder": "O/%s_s%d_%s" % (b, s, arm),
                               "billed_usd": 0.0})
    return f_rows, o_rows


def write_o():
    """The good protocol O files and one changed copy per fault the O checker must find."""
    f_rows, o_rows = o_files()
    write("o/f-rows.jsonl", f_rows)
    write("o/o-rows-good.jsonl", o_rows)

    def variant(name, change):
        rows = [dict(r) for r in o_rows]
        change(rows)
        write("o/%s.jsonl" % name, rows)

    def skip_omin(rows, reason):
        for r in rows:
            if r["arm"] == "O-min" and r["brief"] in ("B19", "B20"):
                r.update(state="missing", rc=None, missing_reason=reason, folder=None, billed_usd=None)

    variant("o-rows-capprio", lambda rows: skip_omin(rows, "cap priority for O"))
    variant("o-rows-lock", lambda rows: skip_omin(rows, "blocked (run lock)"))

    def o_capprio(rows):
        r = next(x for x in rows if x["arm"] == "O")
        r.update(state="missing", rc=None, missing_reason="cap priority for O", folder=None, billed_usd=None)

    variant("o-rows-o-capprio", o_capprio)

    def same_pos(rows):
        rows[1]["position"] = rows[0]["position"]

    variant("o-rows-samepos", same_pos)

    def copy_folder(rows):
        rows[2]["folder"] = rows[2]["folder"] + "-seg1-copy"

    variant("o-rows-copy", copy_folder)
    variant("o-rows-dup", lambda rows: rows.append(dict(rows[0], row=81)))


def main():
    write_t1b()
    write_rr()
    write_o()
    print("fixtures written under", OUT)


if __name__ == "__main__":
    main()
