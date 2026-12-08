old: tests/scripts/mcp_end_to_end.py assertions: 28 new: tests/scripts/mcp_end_to_end.cpp
guard: old=if(Python3_EXECUTABLE) new=none (the program runs on mg_core_tests, present in every preset; the registration leaves the Python block)

Counting rule (research R6): one site per `assert` and per `raise`, plus each statement that raised by itself and
ended the session (Popen of the server, json.loads of a reply, the two `next(...)` project lookups, wait(timeout=10)),
and one row for the reply subscripts (`x["key"]`, `[0]`, len(), comparisons) that raised KeyError/TypeError on a
malformed reply. Every failure ended the old run through `except Exception` -> `FAIL: <repr> at line <n>`, exit 1.
Subject: the real midigenesis_mcp over stdio (process only), 30 s per reply, 10 s for the exit after stdin closes.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 47 | subprocess.Popen raised when the server could not start | protocol | E2E-028 | equivalent |
| 72 | raise "no reply to <method> within 30.0 s while stdin is open" | protocol | E2E-001 | exact |
| 73 | json.loads(reply line) raised on a reply that is not JSON | protocol | E2E-003 | equivalent |
| 75 | raise "reply id <id> != <rid>" | protocol | E2E-002 | exact |
| 84 | raise "<tool>: protocol error <error>" | protocol | E2E-004 | exact |
| 87 | raise "<tool>: <content[0].text[:300]>" (result.isError) | protocol | E2E-005 | exact |
| 88-162 (subscripts) | KeyError/TypeError/IndexError on a missing or ill-typed reply member | protocol | E2E-027 | equivalent |
| 114 | assert init.result.protocolVersion == "2025-11-25" | legacy | E2E-006 | exact |
| 117 | assert {open_session, generator.apply, edit.apply, export.midi, workspace.quota} <= tools | legacy | E2E-007 | exact |
| 119 | assert "mgl" in guide.lower() | legacy | E2E-008 | exact |
| 122 | next(...) raised StopIteration: study.mgl not listed (legacy) | legacy | E2E-009 | equivalent |
| 127 | assert summary track names == {BASS, LEAD} | legacy | E2E-010 | exact |
| 129 | assert metrics.total >= 100 and len(metrics.items) == 10 | legacy | E2E-011 | exact |
| 131 | assert len(idea.steps) > 0 | legacy | E2E-012 | exact |
| 135 | assert "rows" in cmp | legacy | E2E-013 | exact |
| 140 | assert revised.base_revision == comp.revision and not revised.project_changed | legacy | E2E-014 | exact |
| 142 | assert rsum.revision == revised.revision | legacy | E2E-015 | exact |
| 145 | assert data[:4] == b"MThd" and sha256(data) == midi.sha256 and len(data) == midi.bytes | legacy | E2E-016 | exact |
| 146 | assert midi.provenance.written_to_disk is False | legacy | E2E-017 | exact |
| 148 | assert quota.session.calls_used >= 10 | legacy | E2E-018 | exact |
| 150 | assert granted has candidate.write and export.render and audit_total >= 12 | legacy | E2E-019 | exact |
| 156 | assert "2026-07-28" in supportedVersions and resultType == "complete" | modern | E2E-020 | exact |
| 158 | next(...) raised StopIteration: study.mgl not listed (modern) | modern | E2E-021 | equivalent |
| 163 | assert "score-partwise" in xml | modern | E2E-022 | exact |
| 169 | wait(timeout=10) raised TimeoutExpired: no exit within 10 s after stdin closed | exit | E2E-023 | equivalent |
| 170 | assert code == 0, "exit <code>" | exit | E2E-024 | exact |
| 174 | assert every stdout line is a JSON-RPC response (jsonrpc 2.0, id, result xor error), line[:120] | purity | E2E-025 | exact |
| 175 | assert snapshot(root) == before, "the workspace root changed" | workspace | E2E-026 | exact |

Failure report: the old `FAIL: <exception repr> at line <n>` becomes `FAIL: <message> [<id>]` (the id names the map
row instead of the Python line); both are followed by the server's last 20 stderr lines on stderr and exit 1. The pass
line `mcp_end_to_end: OK (<calls> tool calls in 2 eras, <n> requests, exit 0, workspace unchanged)` is unchanged.

Equivalent rows:
- E2E-028, E2E-003, E2E-023: a start failure, a non-JSON reply and the exit timeout print a FAIL line with the same
  meaning instead of an exception repr.
- E2E-027: one helper reports any missing or ill-typed reply member (the old client raised KeyError, TypeError or
  IndexError at the subscript); the verdict (exit 1, no OK line) is the same.
- E2E-009, E2E-021: `next()` without a match raised StopIteration; the new lookup prints `study.mgl not listed`.
Python semantics kept: `x in list` membership and `x in str` substring, truthiness of isError and project_changed,
`is False` as a JSON false, numeric comparisons on the reply's numbers, base64 decoding that skips non-alphabet
characters (validate=False), the SHA-256 from the test-only tests/harness sha256 (FR-003).
Requests: the same methods, params and ids in the same order; request text keeps json.dumps's separators (the server
reads any JSON, research R2). The scripted plan file is written with the exact bytes json.dump wrote. The optional
transcript (second argument) keeps json.dump(indent=1)'s layout and keys.

Test-only addition (mutation cases only): `--program NAME` passes NAME as the child's first argument so the planted
runner program mcp_buffering_standin can stand in for (or relay to) the server; the CTest command line does not use it.
