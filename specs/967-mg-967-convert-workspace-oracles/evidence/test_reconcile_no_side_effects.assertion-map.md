old: tests/scripts/test_reconcile_no_side_effects.py assertions: 10 new: tests/scripts/test_reconcile_no_side_effects.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (registration left in its block; guard unchanged, T2)

Counting rule (research R6): one site per `errors.append(` call. Subject: the native reconcile and readiness tools
(MG_REPO_CHECK_EXE) run against the tree, the git tags, HEAD and ledger bytes around each run, and the plan lint sources
(src/mgl/lint.cpp, include/midigenesis/mgl/lint.h, source text only).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 224 | "lint: missing <rel>" | lint | RNS-001 | exact |
| 230 | "lint: <rel>:<n>: <what>: <line>" | lint | RNS-002 | exact |
| 248 | "<tool>: <kind> side effect in <tool>: <detail>" (Python tool under the guard) | guard | RNS-003 | equivalent |
| 250 | "<tool>: git tags or HEAD changed" (Python tool loop) | guard | RNS-003 | equivalent |
| 252 | "<tool>: .autonomy/ledger.json changed" (Python tool loop) | guard | RNS-003 | equivalent |
| 254 | "<tool>: crashed under the guard: <last line>" (Python tool loop) | guard | RNS-003 | equivalent |
| 258 | "MG_REPO_CHECK_EXE is not set (run through CTest): ..." | env | RNS-004 | exact |
| 266 | "mg_repo_check <tool>: git tags or HEAD changed" | refs | RNS-005 | exact |
| 268 | "mg_repo_check <tool>: .autonomy/ledger.json changed" | ledger | RNS-006 | exact |
| 270 | "mg_repo_check <tool>: exit <n>: <tail>" (exit not 0 or 1) | exit | RNS-007 | exact |

Equivalent rows (guard): the old guard and its four checks ran only for Python tools in TOOLS, which has been empty
since MG-867 (every reconcile and readiness tool is native, `mg_repo_check`). The conversion replaces them with one
check that no Python reconcile, readiness or handoff tool exists under scripts/ (RNS-003). Case guard-inv-1 plants such a
tool (it opens a socket): the old harness, with TOOLS pointed at it in a mutated copy, records the side effect and
fails; the new program fails on the planted file. A Python reconcile tool reappearing would need a native port
(Round 7 rule: tooling is C++), so the guard's process and file hooks are not carried over.
