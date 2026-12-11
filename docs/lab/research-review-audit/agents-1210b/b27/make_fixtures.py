"""Synthetic T2 tree for testing t2_analysis.py (no real run data; nothing here is an outcome).

Usage:  python -I make_fixtures.py --order <t2-order.txt> --out <empty folder>

Same layout as aisong at 8555d5e46: <out>/<brief>_s<seed>_t<t>_k<k>[-a<n>]/result.json and wire.jsonl.
Planted values (see planted()):
  (400,4)  10 loops; 2 truncated, 1 tool_input, 1 loop_limit, 1 provider.max_tokens (not counted)  f .4  h 1  appr 3
  (400,8)  10 loops; 2 truncated, 1 budget.tokens                                                 f .3  h 0  appr 4
  (1500,4) 10 loops; 1 loop_limit + 1 session clamp at 377 (counted); literal requests 1024, 800,
           600, 400 below the cap (full-session values, rulings section 41: not counted)          f .2  h 1  appr 3
  (1500,8) 10 loops; 1 truncated; literal requests 1024 and 800 (not counted); plan dispatch at
           1000 (below the cap, the plan call: not counted)                                        f .1  h 0  appr 5 + b%3
  Every song also sends three requests at its role cap.
Special rows: 3-24 attempt 1 is a 0-token credit refusal with decoy values, the real song is in "-a2";
  76 configuration mismatch; 80 cap stop; 83 f capped at 1 (2 loops, 2 truncated, 1 reduced);
  88 plan refused (0 loops, f undefined); 92 only a 0-token refusal; 96 no folder.
"""
import argparse
import json
import os

USD = {(400, 4): 1.00, (400, 8): 1.20, (1500, 4): 1.50, (1500, 8): 1.80}


def read_order(path):
    with open(path, encoding="utf-8") as f:
        return [dict(zip(("pos", "block", "brief", "seed", "t", "k"), [int(x) if x.isdigit() else x for x in ln.strip().split("|")]))
                for ln in f if ln.strip() and not ln.startswith("#")]


def planted(row):
    """The planted song for a row: failure strings, loops, approvals, reduced dispatch values, plan cap, usd."""
    c, b = (row["t"], row["k"]), row["block"]
    s = {"loops": 10, "fails": [], "approved": 0, "reduced": [], "literals": [], "plan_cap": 8192, "usd": USD[c],
         "committed": True, "plan_ok": True}
    if c == (400, 4):
        s.update(fails=["melody: response.truncated"] * 2 + ["bass: response.tool_input", "drums: tool.loop_limit",
                                                             "arranger: provider.max_tokens"], approved=3,
                 literals=[1024, 800, 600, 400])
    elif c == (400, 8):
        s.update(fails=["melody: response.truncated"] * 2 + ["harmony: budget.tokens"], approved=4)
    elif c == (1500, 4):
        s.update(fails=["drums: tool.loop_limit"], approved=3, reduced=[377], literals=[1024, 800, 600, 400])
    else:
        s.update(fails=["melody: response.truncated"], approved=5 + b % 3, plan_cap=1000, literals=[1024, 800])
    if row["pos"] == 83:
        s.update(loops=2, fails=["melody: response.truncated"] * 2, reduced=[700], approved=3)
    if row["pos"] == 88:
        s.update(loops=0, fails=[], approved=0, committed=False, plan_ok=False, usd=0.05)
    return s


def write(folder, result, wire):
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, "result.json"), "w", encoding="utf-8") as f:
        json.dump(result, f, indent=1)
    with open(os.path.join(folder, "wire.jsonl"), "w", encoding="utf-8") as f:
        f.writelines(json.dumps(w) + "\n" for w in wire)


def song_files(row, s, cap_stop=False, turns=None):
    sends = [s["plan_cap"]] + ([] if not s["plan_ok"] else [row["t"]] * 3 + s["literals"] + s["reduced"])
    wire, n = [], 0
    for cap in sends:
        n += 1
        wire.append({"event": "dispatch", "id": f"T#{n}", "max_tokens": cap, "worst_usd": 0.3})
        wire.append({"event": "result", "id": f"T#{n}", "ok": True, "input_tokens": 1000, "output_tokens": 200,
                     "charged_usd": s["usd"] / len(sends)})
    if cap_stop:
        wire.append({"event": "refused", "target": "T", "worst_usd": 0.5})
    res = {"command": "aisong", "max_tokens": 8192, "role_max_tokens": row["t"], "role_tool_turns": turns or row["k"],
           "session_output_tokens": 32768, "seed": row["seed"], "brief": {"id": row["brief"]}, "wall_ms": 60000 + row["pos"],
           "utc": f"2026-12-10T12:{row['pos'] % 60:02d}:00Z",
           "plan": {"status": "proposed" if s["plan_ok"] else "refused", "real_path": "ok" if s["plan_ok"] else "failed"},
           "wire_log_totals": {"input_tokens": 1000 * len(sends), "output_tokens": 200 * len(sends),
                               "charged_usd": sum(w["charged_usd"] for w in wire if w["event"] == "result"),
                               "refused_by_cap": 1 if cap_stop else 0}}
    if s["plan_ok"]:
        res["generation"] = {"tool_loops": s["loops"], "tool_loops_durable": s["loops"], "tool_loop_failures": s["fails"],
                             "proposals": {"approved": s["approved"]}}
        res["final"] = {"committed": s["committed"]}
    return res, wire


def refusal_files(row):
    """A 0-token credit refusal attempt, with decoy generation values that must never be read."""
    wire = [{"event": "dispatch", "id": "T#1", "max_tokens": 8192, "worst_usd": 0.191},
            {"event": "result", "id": "T#1", "ok": False, "input_tokens": 0, "output_tokens": 0, "charged_usd": 0.0,
             "http_status": 400, "failure_message": "Your credit balance is too low to access the API"}]
    res = {"command": "aisong", "role_max_tokens": row["t"], "role_tool_turns": row["k"], "session_output_tokens": 32768,
           "seed": row["seed"], "brief": {"id": row["brief"]}, "plan": {"status": "error", "real_path": "failed"},
           "generation": {"tool_loops": 1, "tool_loop_failures": ["x: tool.loop_limit"], "proposals": {"approved": 99}},
           "final": {"committed": True},
           "wire_log_totals": {"input_tokens": 0, "output_tokens": 0, "charged_usd": 0.0, "refused_by_cap": 0}}
    return res, wire


def build(order_path, out):
    for row in read_order(order_path):
        base = os.path.join(out, f"{row['brief']}_s{row['seed']}_t{row['t']}_k{row['k']}")
        if row["pos"] == 96:
            continue
        if 3 <= row["pos"] <= 24 or row["pos"] == 92:
            write(base, *refusal_files(row))
            if row["pos"] == 92:
                continue
            base += "-a2"
        write(base, *song_files(row, planted(row), cap_stop=row["pos"] == 80, turns=4 if row["pos"] == 76 else None))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--order", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    build(a.order, a.out)
    print("synthetic T2 tree written to", a.out)
