old: tests/scripts/mcp_interactive_check.py assertions: 5 new: tests/scripts/mcp_interactive_check.cpp
guard: old=if(Python3_EXECUTABLE) new=none (the program runs on mg_core_tests, present in every preset; the registration leaves the Python block)

Counting rule (research R6 applied to a script with no check() helper): one site per failing exit (each `print("FAIL:
...")` + `return 1`) and per expression that raised and ended the run (Popen of the server, json.loads of the
tools/list reply, the ["result"]["tools"] subscripts). Subject: the real midigenesis_mcp over stdio (process only).
Timeout: 15 s per reply, as the old TIMEOUT constant.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 18 | subprocess.Popen(args) raised when the server could not start (traceback, exit 1) | init | MIC-001 | equivalent |
| 36 | "FAIL: no reply to initialize while stdin is open" | init | MIC-002 | exact |
| 41 | "FAIL: no reply to tools/list while stdin is open" | list | MIC-003 | exact |
| 43.1 | json.loads(lines[1]) raised on a reply that is not JSON (traceback, exit 1) | parse | MIC-004 | equivalent |
| 43.2 | ["result"]["tools"] raised on a reply without result.tools (traceback, exit 1) | parse | MIC-005 | equivalent |

Messages keep the old text and gain a ` [<id>]` suffix; the pass line `mcp_interactive: OK (<n> tools)` is unchanged.

Equivalent rows:
- MIC-001: a start failure (after the harness's retries of the Windows start-failure codes, MG-966) prints
  `FAIL: the server did not start: <exe>` instead of a traceback.
- MIC-004, MIC-005: print `FAIL: tools/list reply is not JSON: ...` / `FAIL: tools/list reply has no result.tools:
  ...` instead of a traceback; len() accepts a list or an object in both versions.
Waiting: the old client counted stdout lines read by a thread and waited up to 15 s for the first and for the second
line; the new one reads the first line and then the next line with mgh::Session::readLine(15 s) each, stdin open in
both. The child is killed on every exit path (old `finally: p.kill()`, new Session destructor).

Test-only addition (mutation cases only, FR-011 style): `--program NAME` passes NAME as the child's first argument so
the planted runner program mcp_buffering_standin can stand in for the server; the CTest command line does not use it.
