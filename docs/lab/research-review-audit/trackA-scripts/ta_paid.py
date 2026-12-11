"""Track A pinned helper for the paid outputs (standard library only; reads files, sends nothing).
Run with `python3 -I` (Linux, Mac) or `py -3 -I` (Windows).

  ta_paid.py totals WIRE.jsonl [--against SUMMARY.json [KEY.PATH]]
        the totals of real_validation.cpp wireLogTotals() at 3190b5597 (P-1); with --against, compared with the stored
        object at KEY.PATH (default wire_log_totals): integers exact, charged_usd as the same double; wall_ms_sum skipped
  ta_paid.py provenance WIRE.jsonl SUMMARY.json
        dispatch models, answer models and the summary's model and effort (P-2)
  ta_paid.py share BEFORE AFTER [WIRE.jsonl...]
        a key-ring share file before and after a leg: BEFORE must be a byte prefix of AFTER, and every appended line's
        id must belong to one of the named concurrent wire logs (none named: nothing may be appended) (S-5)
  ta_paid.py room ROOMS.csv
        the arm C room rule (rp031-stage1-commands.md): rows brief,room_usd,decision,c_cost_usd in run order; before
        each brief the threshold is 2 x the largest C cost so far, or 5.00 before the first; start only if room >=
        threshold. decision is `start` or `not_started`; c_cost_usd is blank for a brief not started (P-12)

Exit 0 ok, 1 a failed check, 2 usage or input.
"""
import csv
import json
import sys

MODEL, EFFORT = "claude-opus-5-5", "medium"


def lines(path, data=None):
    """The JSON objects of a .jsonl file, as the C++ reader takes them: trimmed lines, blank and non-object skipped."""
    out = []
    for raw in (open(path, "rb").read() if data is None else data).split(b"\n"):
        raw = raw.strip()
        if not raw:
            continue
        try:
            o = json.loads(raw.decode("utf-8"))
        except ValueError:
            continue
        if isinstance(o, dict):
            out.append(o)
    return out


def num(o, k, cast):  # asInt()/asDouble() with default 0 for an absent or non-number value
    v = o.get(k)
    return cast(v) if isinstance(v, (int, float)) and not isinstance(v, bool) else cast(0)


def totals(path):
    t = dict(dispatched=0, results=0, results_ok=0, dispatched_without_result=0, input_tokens=0, output_tokens=0,
             cache_creation_tokens=0, cache_read_tokens=0, reasoning_tokens=0, wall_ms_sum=0,
             tool_calls_in_answers=0, charged_usd=0.0, refused_by_cap=0, uncertain_not_resent=0, replay_refused=0)
    dispatched, resulted = set(), set()
    for o in lines(path):  # file order, as the C++ loop; charged_usd summed as a double in that order
        ev = o.get("event") if isinstance(o.get("event"), str) else ""
        if ev == "dispatch":
            t["dispatched"] += 1
            dispatched.add(str(o.get("id")))
        elif ev == "result":
            t["results"] += 1
            resulted.add(str(o.get("id")))
            t["results_ok"] += 1 if o.get("ok") is True else 0
            for k in ("input_tokens", "output_tokens", "cache_creation_tokens", "cache_read_tokens",
                      "reasoning_tokens"):
                t[k] += num(o, k, int)
            t["wall_ms_sum"] += num(o, "wall_ms", int)
            t["tool_calls_in_answers"] += num(o, "tool_calls", int)
            t["charged_usd"] += num(o, "charged_usd", float)
        elif ev == "refused":
            t["refused_by_cap"] += 1
        elif ev == "uncertain_not_resent":
            t["uncertain_not_resent"] += 1
        elif ev == "replay_refused":
            t["replay_refused"] += 1
    t["dispatched_without_result"] = len(dispatched - resulted)
    return t


def totals_cmd(argv):
    t = totals(argv[0])
    print(json.dumps(t, indent=1))
    print("charged_usd repr:", repr(t["charged_usd"]))
    if len(argv) < 2 or argv[1] != "--against":
        return 0
    stored = json.load(open(argv[2], encoding="utf-8"))
    for k in (argv[3] if len(argv) > 3 else "wire_log_totals").split("."):
        stored = stored[k]
    def differs(k):  # a stored 0 may be written without a decimal point, so charged_usd is compared as a double
        return k not in stored or (float(stored[k]) if k == "charged_usd" else stored[k]) != t[k]
    bad = [f"{k}: recomputed {t[k]!r}, stored {stored.get(k)!r}" for k in t if k != "wall_ms_sum" and differs(k)]
    for b in bad:
        print("FAIL:", b)
    print("ok: equal (wall_ms_sum not compared)" if not bad else f"{len(bad)} difference(s)")
    return 1 if bad else 0


def provenance(wire, summary):
    ls = lines(wire)
    sent = sorted({str(o.get("model")) for o in ls if o.get("event") == "dispatch"})
    answered = sorted({str(o.get("response_model")) for o in ls if o.get("event") == "result"})
    s = json.load(open(summary, encoding="utf-8"))
    effort = s.get("effort", (s.get("budget") or {}).get("effort"))
    print(json.dumps({"dispatch_models": sent, "answer_models": answered, "summary_model": s.get("model"),
                      "effort": effort}, indent=1))
    bad = []
    if sent != [MODEL]:
        bad.append(f"dispatch models {sent}")
    if s.get("model") != MODEL:
        bad.append(f"summary model {s.get('model')!r}")
    if effort != EFFORT:
        bad.append(f"effort {effort!r}")
    for b in bad:
        print("FAIL:", b)
    print("timeout: not in the wire log or the summary at 3190b5597; checked from the recorded command line")
    return 1 if bad else 0


def share(before, after, wires):
    a, b = open(before, "rb").read(), open(after, "rb").read()
    if not b.startswith(a):
        print("FAIL: BEFORE is not a prefix of AFTER (the share file was rewritten)")
        return 1
    allowed = {str(o.get("id")) for w in wires for o in lines(w)}
    added = lines(None, b[len(a):])
    if len(added) != sum(1 for x in b[len(a):].split(b"\n") if x.strip()):
        print("FAIL: an appended line is not a JSON object")
        return 1
    bad = [o for o in added if str(o.get("id")) not in allowed]
    print(f"appended lines {len(added)}; from the named concurrent streams {len(added) - len(bad)}; other {len(bad)}")
    return 1 if bad else 0


def room(path):
    from decimal import Decimal  # the room log holds decimal text; compared exactly
    costs, bad = [], []
    with open(path, newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            threshold = 2 * max(costs) if costs else Decimal("5.00")
            want = "start" if Decimal(r["room_usd"]) >= threshold else "not_started"
            print(f"{r['brief']}: room {r['room_usd']}, threshold {threshold}, rule {want}, logged {r['decision']}")
            if want != r["decision"]:
                bad.append(r["brief"])
            if r["decision"] == "start":
                costs.append(Decimal(r["c_cost_usd"]))
    for b in bad:
        print("FAIL: decision differs for", b)
    return 1 if bad else 0


def main(argv):
    if len(argv) == 2 and argv[0] == "room":
        return room(argv[1])
    if len(argv) >= 2 and argv[0] == "totals":
        return totals_cmd(argv[1:])
    if len(argv) == 3 and argv[0] == "provenance":
        return provenance(argv[1], argv[2])
    if len(argv) >= 3 and argv[0] == "share":
        return share(argv[1], argv[2], argv[3:])
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
