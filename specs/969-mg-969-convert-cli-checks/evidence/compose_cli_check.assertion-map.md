old: tests/scripts/compose_cli_check.py assertions: 18 new: tests/scripts/compose_cli_check.cpp
guard: old=if(MIDIGENESIS_BUILD_QT AND Python3_EXECUTABLE) new=if(MIDIGENESIS_BUILD_QT) (tests/revision_route.cmake; TIMEOUT 600 and ENVIRONMENT PATH/QT_PLUGIN_PATH kept)

Counting rule (research R6): one site per `check(` call (16: lines 53, 58, 60, 62, 64, 65, 69, 72, 73, 75, 77, 79, 82,
84, 87, 90), plus the two kinds of raising lookups of the old check: `j["branches"]` / `b["name"]` in `branches()`
(line 40) and the `j["report"]`, `rep[...]`, `j[...]` lookups of the compose result (counted once at line 71).
Subject: the real `midigenesis_ws compose` and its workspace verbs (processes only; JSON read with the test-only
reader); per-call timeout 300 s kept; zero provider calls is read from the program's own report.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 40 | `j["branches"]`, `b["name"]` of `info --json` (KeyError raised) | branches | CMP-017 | equivalent |
| 53 | "create: rc=%d %s" | create | CMP-001 | exact |
| 58 | "unknown option refused with exit 2: rc=%d" | refusal | CMP-002 | exact |
| 60 | "--rounds 9 refused with exit 2: rc=%d" | refusal | CMP-003 | exact |
| 62 | "unknown preset refused: rc=%d %s" | refusal | CMP-004 | exact |
| 64 | "missing workspace refused: rc=%d" | refusal | CMP-005 | exact |
| 65 | "refusals wrote nothing" (branch list unchanged) | refusal | CMP-006 | exact |
| 69 | "compose: rc=%d %s" (exit 0, JSON, ok true) | compose | CMP-007 | equivalent |
| 71 | `j["report"]`, `rep[...]`, `j["proposal"]["branch"]` lookups (KeyError raised) | compose | CMP-018 | equivalent |
| 72 | "title and bars: %s %s" (title "Short study", bars 16) | compose | CMP-008 | exact |
| 73 | "stages: %s" (plan, foundation, rhythm, orchestration, review) | compose | CMP-009 | exact |
| 75 | "offline review: %s" (critique_stop set, calls 0, provider_calls 0, variant offline) | compose | CMP-010 | exact |
| 77 | "main unchanged" (main_unchanged is true) | compose | CMP-011 | exact |
| 79 | "proposal branch %s listed" | compose | CMP-012 | exact |
| 82 | "export of the proposal: rc=%d %s" (exit 0, file over 100 bytes) | compose | CMP-013 | exact |
| 84 | "main's history unchanged" | compose | CMP-014 | equivalent |
| 87 | "text form: rc=%d %s %s" (main unchanged, no provider was contacted, draft branch) | text | CMP-015 | exact |
| 90 | "usage lists compose" | text | CMP-016 | exact |

Equivalent rows: CMP-017 / CMP-018 replace an uncaught KeyError (traceback, exit 1, no OK line) by one
`FAIL <id>: missing field <name>` line and exit 1 at the same step. CMP-007 prints the result as sorted-key JSON instead
of a Python dict repr (diagnostic only). CMP-014 compares the two history documents with the test-only reader (value
equality; both come from the same program, so number spellings agree), where the old check compared parsed Python
values; two non-JSON histories compare equal in both.
