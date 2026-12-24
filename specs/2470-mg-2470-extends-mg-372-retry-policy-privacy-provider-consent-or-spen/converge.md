# Outside converge: MG-2470
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (1)
Skill result: tasks_appended (Phase 7, T013..T013)

Entry chain used below (E): `midigenesis_ws` main src/cli_ws/main.cpp:41 (wmain) / :55 (main) -> :52/:62 `mg::wscli::run`
-> src/cli_ws/ws_cli.cpp:2733 `run` -> :2788 `take-history` -> :493 `cmdTakeHistory` (opens with `openReadOnly`, :495).
Gate tests (all labels `tier_gate`, all Passed in gate 2): `backlog.r8_197.ac01`, `core.take_history_standalone`
(tests/workspace/CMakeLists.txt:277-283, source tests/core_standalone/take_history_check.cpp), `cli.ws_take_history`
(tests/cli/CMakeLists.txt:2038-2043, source tests/cli/ws_take_history_check.cpp). The studio panel is split off (spec Notes).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | E -> ws_cli.cpp:513 `readTakeHistory` -> src/workspace/take_history.cpp:87; rows :157-175 (take, outcome :160, class/decision :161-164, counted :165, retry_of :166, retried_by :169) | yes | backlog.r8_197.ac01; cli.ws_take_history (tier_gate) | Passed; Passed | text line ws_cli.cpp:527-529 `chain N take K ... class= decision= counted= retry_of= by=` | cli.ws_take_history (counts "chain 1 take ", :97); ac01 checks every field (take_history_check.cpp:65-74) | - |
| FR-002 | take_history.cpp:107-120 groups by journal `retryOf`; numbers by position :158 | yes | backlog.r8_197.ac01 | Passed | take numbers 1..n | ac01 take order and predecessor (:68, :71), count vs recorded (:63) | - |
| FR-003 | take_history.cpp:74-81 `countedFor` (journal `countedMicros`, ledger `attemptCharge`, nullopt = unknown) | yes | backlog.r8_197.ac01; core.take_history_standalone | Passed; Passed | `counted=unknown` (ws_cli.cpp:528), JSON `counted_micros: null` (take_history.cpp:199) | ac01 sum = `budgetUsage` (:75-76); details priced/unpriced (:236-264) | - |
| FR-004 | take_history.cpp:170-182 one candidate per chain + proposal state from `proposals` :131-134 | yes | backlog.r8_197.ac01; cli.ws_take_history | Passed; Passed | `chain N candidate ID proposal pending` (ws_cli.cpp:531-532) | cli.ws_take_history (:97-98 "proposal pending"); ac01 pending then approved (:79, :101) | - |
| FR-005 | take_history.cpp:178 `ws.take_history.inconsistent`, no candidate | yes | core.take_history_standalone | Passed | `chain N ws.take_history.inconsistent: no candidate is named; its records do not agree` (ws_cli.cpp:530) | details F2 checks code and that neither id appears in JSON (:185-200); the CLI text is not tested | - |
| FR-006 | E opens read-only (ws_cli.cpp:495 `openReadOnly`); take_history.cpp:89 uses `store.read()` only | yes | core.take_history_standalone; cli.ws_take_history | Passed; Passed | none | details F3 probe (event count + heads, :283-300); CLI event count (:71-79, :106). Rows, files and other tables are not compared (see SC-004) | - (structural: read-only open) |
| FR-007 | approval path is existing; history only reads it (take_history.cpp:131-134) | yes (read) | backlog.r8_197.ac01 | Passed | proposal `pending` until accepted | ac01 heads unchanged before approve, moved after (:96, :100); planted self-applied run caught (:136) | - |
| FR-008 | take_history.cpp:42-43 defaults `not recorded`; one-take chains when no `retryOf` :112 | yes | core.take_history_standalone | Passed | `not recorded` (take_history.h:23) | details older-project block (:223-234) | - |
| FR-009 | ws_cli.cpp:111 table entry, :212 help, :493-538 text and `--json` with schema (take_history.cpp:209) | yes | cli.ws_take_history | Passed | help `take-history DIR [--task ID] [--json]` (ws_cli.cpp:212); JSON `"schema":"mg.take_history/1"` | cli.ws_take_history (:89 schema); help text not tested | - |
| FR-014 | E -> ws_cli.cpp:497-509 -> take_history.cpp:216 `tasksWithTakes` | yes | cli.ws_take_history; core.take_history_standalone | Passed; Passed | `TASK ROLE takes=N`; `no AI task of this song has made a request` (ws_cli.cpp:507-508) | cli.ws_take_history JSON list (:81-85); empty text not tested | - |
| FR-012 | take_history.cpp:112 one chain per first take, :139-142 cap 100 + `truncated` | yes | core.take_history_standalone | Passed | `N later chains are not shown` (ws_cli.cpp:536) | details 103 requests -> 100 + truncated 3 (:229-230); text line not tested | - |
| FR-010 | take_history.cpp:23-38 only policy words and short actor labels pass | yes | core.take_history_standalone; cli.ws_take_history | Passed; Passed | none | details F4 (:265-281); CLI no secret, no path (:100-101) | - |
| FR-011 | n/a (process): tests use `retry_scenario::ScriptedProvider` and mocks only; no provider call in the code path | n/a | backlog.r8_197.ac01 | Passed | none | n/a | - |
| FR-013 | take_history.cpp:87-186 single read | yes | core.take_history_standalone | Passed | none | details 100 chains x 10 under 1000 ms (:301-313) | - |
| SC-001 | as FR-001/FR-002 | yes | backlog.r8_197.ac01 | Passed | take list | ac01 chains of 1, 2, 3, 6 (:89) | - |
| SC-002 | as FR-003 | yes | backlog.r8_197.ac01 | Passed | counted values | ac01 (:75-76) | - |
| SC-003 | as FR-004/FR-007 | yes | backlog.r8_197.ac01 | Passed | proposal pending | ac01 one candidate record (:80-82), heads (:96) | - |
| SC-004 | as FR-006 | yes | core.take_history_standalone; cli.ws_take_history | Passed; Passed | none | tests compare event count and branch heads only (take_history_check.cpp:284-289; ws_take_history_check.cpp:71-78), not the content hash SC-004 names | test does not check it |
| SC-005 | planted F1 `unlinked` (take_history_check.cpp:106-123, :135) | yes | backlog.r8_197.ac01 | Passed | none | ac01 asserts F1 is caught | - |

## Gaps
1. SC-004: "content hash unchanged" is not checked; the read-only probes compare only the event count and branch heads
   (tests/core_standalone/take_history_check.cpp:284-289, tests/cli/ws_take_history_check.cpp:71-78). The product opens the
   song read-only (src/cli_ws/ws_cli.cpp:495), so a write is unlikely, but the promise is not proved as worded. Task T013. [lost-work]
