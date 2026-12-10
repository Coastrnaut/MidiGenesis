"""Checks t2_runlog.py on the synthetic logs in fixtures/ (no real T2 log is read). python -I -B test_t2_runlog.py"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import t2_runlog  # noqa: E402

FX = os.path.join(HERE, "fixtures")
results = []


def check(name, ok):
    results.append(ok)
    print(("PASS " if ok else "FAIL ") + name)


def row(out, session, n):
    return next(r for r in out["rows"] if r["session"] == session and r["row"] == n)


# 1. Key switch mid-run, then an attempt-2 rerun from FROW 3 in a second session.
ks = t2_runlog.parse(os.path.join(FX, "keyswitch.log"), {1: "key-2", 2: "key-3"})
check("two sessions", len(ks["sessions"]) == 2)
check("rows 1, 2 on the given start key", row(ks, 1, 1)["key"] == row(ks, 1, 2)["key"] == "key-2")
check("row 3 key from the ks.sh disclosure line", (row(ks, 1, 3)["key"], row(ks, 1, 3)["key_source"])
      == ("key-2", "ks.sh disclosure line"))
check("row 4 on the next key after the switch", (row(ks, 1, 4)["key"], row(ks, 1, 4)["key_source"])
      == ("key-3", "next after key-2 (switch at row 3)"))
check("row 3 stop reason: key refusal", row(ks, 1, 3)["stop_reason"] == ["key refusal"])
check("row 3 rerun is attempt 2 on key-3", (row(ks, 2, 3)["attempt"], row(ks, 2, 3)["key"]) == (2, "key-3"))
check("row 4 second send is attempt 2", row(ks, 2, 4)["attempt"] == 2)
check("rows 1, 2 skipped in session 2, no attempt", [(row(ks, 2, n)["status"], row(ks, 2, n)["attempt"]) for n in (1, 2)]
      == [("skipped", None)] * 2)
check("start/end times and minutes of row 1", (row(ks, 1, 1)["start"], row(ks, 1, 1)["end"], row(ks, 1, 1)["minutes"])
      == ("2026-12-10 09:00:06", "2026-12-10 09:10:06", 10))
check("preceding MIDI batch per session (M5a, then M5b)",
      row(ks, 1, 1)["preceding_midi_batch"] == "M5a" and row(ks, 2, 3)["preceding_midi_batch"] == "M5b")
check("cell fields from the row line", row(ks, 1, 2)["cell"] == {"brief": "B02", "seed": 12, "role_max_tokens": 1500,
                                                                   "role_tool_turns": 8})
check("session END counts", (ks["sessions"][0]["songs"], ks["sessions"][0]["stops"]) == (4, 1))
check("lead hand line ignored", 19 in ks["ignored_line_numbers"])
check("stale env fields dropped (2 lines)", ks["stale_env_fields_dropped"] == 2)
text = json.dumps(ks)
check("stale env values never returned", "room.log" not in text and "agents active" not in text.lower())
check("result values never returned (decoys)", all(d not in text for d in ("9.876543", "DECOY", "77", "66", "dwr")))
check("spend values never returned", all(d not in text for d in ("1.400000", "2.091000", "S=")))
ks0 = t2_runlog.parse(os.path.join(FX, "keyswitch.log"))
check("no start key given: unknown until the switch", row(ks0, 1, 1)["key"] is None and row(ks0, 1, 4)["key"] == "key-3")
check("no start key given for session 2: unknown, not carried", row(ks0, 2, 3)["key"] is None)

# 2. Stop reasons.
st = t2_runlog.parse(os.path.join(FX, "stops.log"))
s = st["sessions"]
check("six sessions", len(s) == 6)
check("dry run refused: row status and session stop", row(st, 1, 5)["status"] == "dry_run_refused"
      and row(st, 1, 5)["stop_reason"] == ["dry run refused rc=97"] and s[0]["stop"] == "dry run refused")
check("raw dry-run tail lines ignored", {4, 5, 6} <= set(st["ignored_line_numbers"]))
check("tail alarm", row(st, 2, 5)["stop_reason"] == ["tail alarm > 6.00 (lane paused, exit 6)"] and s[1]["stop"] == "tail alarm")
check("credit gate fail", row(st, 3, 5)["status"] == "gate_failed" and row(st, 3, 5)["stop_reason"] == ["credit gate fails"])
check("rc 7 stop attached to the row", row(st, 4, 5)["stop_reason"] == ["STOP: row 5 rc=7 (no resend)"]
      and row(st, 4, 5)["rc"] == "7")
check("all keys refused", row(st, 5, 5)["stop_reason"] == ["key refusal", "STOP: usage-limit stop and no key left "
                                                           "(keys 2-5 refused); lane stops"]
      and s[4]["stop"].startswith("key switch: key-5 already"))
check("row 5 attempts count every send across sessions", [row(st, n, 5)["attempt"] for n in (2, 4, 5)] == [1, 2, 3])
check("time stop: not started, block from the block line", (row(st, 6, 9)["status"], row(st, 6, 9)["block"],
      row(st, 6, 9)["stop_reason"]) == ("not_started", 3, ["time stop (Sat 22:30)"]))
check("decoys in stops.log never returned", "DECOY" not in json.dumps(st) and "9.876543" not in json.dumps(st))

# 3. CRLF, false stop with 0 songs; reserve end from inline lines.
fs = t2_runlog.parse(os.path.join(FX, "crlf-falsestop.log"))
check("CRLF false stop: one session, no rows, stop reason", len(fs["sessions"]) == 1 and fs["rows"] == []
      and fs["sessions"][0]["stop"] == "reserve S unreadable" and fs["ignored_line_numbers"] == [4])
rv = t2_runlog.parse_lines([
    "2026-12-12 20:00:00 EST T2 blocks 4..4 start: driver t2run.sh, wrapper v6 x; label 'y'; remaining R alloc 0",
    "2026-12-12 20:00:01 EST T2 block 4 start: rows 13 14 15 16 ; preceding MIDI batch M7",
    "2026-12-12 20:00:02 EST reserve share reached 100.00 (S=100.010000): study ends; block 4 incomplete (0 of 4)"])
check("reserve 100.00 ends the study, S not returned", rv["sessions"][0]["stop"] == "reserve share reached 100.00: "
      "study ends" and "100.01" not in json.dumps(rv))
check("deterministic", json.dumps(t2_runlog.parse(os.path.join(FX, "keyswitch.log"), {1: "key-2"}), sort_keys=True)
      == json.dumps(t2_runlog.parse(os.path.join(FX, "keyswitch.log"), {1: "key-2"}), sort_keys=True))

print(f"{sum(results)}/{len(results)} checks passed")
sys.exit(0 if all(results) else 1)
