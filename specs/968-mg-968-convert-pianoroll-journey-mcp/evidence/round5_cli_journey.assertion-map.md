old: tests/scripts/round5_cli_journey.py assertions: 18 new: tests/scripts/round5_cli_journey.cpp
guard: old=if(MIDIGENESIS_BUILD_QT AND Python3_FOUND AND TARGET midigenesis_ws) new=if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws)

Counting rule (research R6): one site per `need(` call and per ORACLE print, plus the statements that raised by
themselves and ended the run: the oracle's json.loads (line 195), and one row each for the reply subscripts
(KeyError/TypeError on a missing member), len() of a non-sized value, float() in r4 and an unhashable dict key in the
metrics maps (all tracebacks with exit 1 in the old journey). Subject: the real midigenesis_ws executable (process
only, 300 s per call as before) and the committed oracle oracles/cli_album_process.json (pinned in fixture-pins.txt).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 99 | need(rc == 0, "create: rc=<rc> <j>") | process | CJ-001 | exact |
| 103 | need(rc == 0, "album set: rc=<rc> <j>") | process | CJ-002 | exact |
| 110 | need(rc == 0, "add-track <id>: rc=<rc> <j>") | process | CJ-003 | exact |
| 116 | need(rc == 0, "sequence preview: rc=<rc> <j>") | process | CJ-004 | exact |
| 121 | need(unchanged, "preview stored nothing") | process | CJ-005 | exact |
| 129 | need(rc == 7 and code == "ws.album.stale" and unchanged, "stale apply refused with nothing stored") | process | CJ-006 | exact |
| 132 | need(rc == 0, "apply: rc=<rc> <j>") | process | CJ-007 | exact |
| 136 | need(rc == 0, "check: rc=<rc> <j>") | process | CJ-008 | exact |
| 143 | need(rc == 0 and j.get("ok"), "metrics: rc=<rc> <j>") | process | CJ-009 | exact |
| 151 | need(rc == 0, "export: rc=<rc> <j>") | process | CJ-010 | exact |
| 161 | need(match and len(manifest["tracks"]) == 4, "manifest hashes match the files") | process | CJ-011 | exact |
| 104-159 (subscripts) | j["..."] / t["..."] raised KeyError on a missing member (traceback, exit 1) | process | CJ-014 | equivalent |
| 140 | len(arc["rules"]) raised TypeError on a non-sized value | process | CJ-016 | equivalent |
| 39 | float(v) in r4 raised on a list or object value | process | CJ-017 | equivalent |
| 147 | a list or object as a motif name or curve id raised TypeError (unhashable dict key) | process | CJ-018 | equivalent |
| 193 | "ORACLE cli_album_process: missing oracles/cli_album_process.json" + regenerate line | oracle | CJ-012 | exact |
| 195 | json.loads(oracle text) raised on an oracle that is not JSON (traceback, exit 1) | oracle | CJ-015 | equivalent |
| 197 | "ORACLE cli_album_process: <first difference>" + regenerate line | oracle | CJ-013 | exact |

Messages keep the old text (`FAIL cli_album_process <what>`, `ORACLE ...`) and gain a ` [<id>]` suffix; `<j>` is
printed as Python's repr of the parsed reply. Both pass lines are unchanged (`journey cli_album_process: OK steps=12
stages=compile,album_sequencing,metrics,export (scripted person, no model)` and `round5_cli_journey: OK steps=12`).

Equivalent rows: CJ-014, CJ-016, CJ-017, CJ-018 and CJ-015 print a FAIL/ORACLE line naming the member or value
instead of a traceback; the verdict (exit 1, no OK line) is unchanged. A midigenesis_ws call that times out (300 s)
or cannot start raised TimeoutExpired/OSError in the old journey and prints `FAIL cli_album_process ...` now.

Record and comparison: the same steps, step names, stages, actors, statuses and observation fields; identifiers,
tokens, times and paths are never recorded (tokens only go back to midigenesis_ws as --base values). Energies and
curve values go through r4 = round(float(v), 4) + 0.0 (printf %.4f, correctly rounded, then Python's float repr).
The record is rendered as Python's canonical text, parsed back and compared value by value with the oracle by the
old first_diff rules (numbers by value, type mismatch, list items then length, missing keys then extra keys), as the
old journey did (research R5 spoke of a text compare; the conversion keeps the old value compare, and
--write-oracles writes the canonical text). The record's `regenerate` field keeps the old text verbatim because it is
part of the pinned oracle (FR-007); it names the removed Python command until a later feature refreshes the oracle.
