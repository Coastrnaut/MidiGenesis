# Converge: MG-1334 (feat/group-8-evidence-tools)

Result on 24 December 2026: converged. No task was appended to tasks.md. T020 is still open: the
`ctest --preset agent-ninja-product` run was not done in the slot.

The stream code path is: tools/evidence/main.cpp:21 `main` -> tools/evidence/cli.cpp:116 `runCli` ->
tools/evidence/commands.cpp:21 `builtinCommands` -> tools/evidence/spend_stream.cpp:523 `spendStreamCommand` (`stream create`,
`show`, `lock-check`, `hold`).

Two more code paths take the stream lock or check it:
- The `run` command: tools/evidence/run.cpp:337-343 `takeStreamLock`.
- The `run-all` command: tools/evidence/runall.cpp:328, which holds the lock for the whole run-all. Its entries run with
  `--stream-held yes`.

The run preflight check (`checkProfile`, paid branch) is at tools/evidence/run_preflight.cpp:274-286.

Tests:
- `backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg`, with LABELS evidence. It is cmake -P spend_stream.cmake,
  and it runs the real binary.
- `evidence.run_preflight_selftest`, with LABELS evidence and TIMEOUT 900.

Abbreviations in the table:
- S = tools/evidence/spend_stream.cpp
- F = tools/evidence/run_preflight.cpp
- A = cap_0048
- B = run_preflight_selftest

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | S:168 create (stream.json, cap.json, ledger via BudgetJournal::create) | A create | none |
| FR-002 | S:168-243 refusals, S:203-205 key_fenced | A refusals; plant key-fence-skipped red | none |
| FR-003 | S own ledger, cap, lock and key per stream | A | none |
| FR-004 | S:248 show | A show | none |
| FR-005 | S:293 lock-check (second holder through std::async) | A lock_check | none |
| FR-006 | F:274-286 stream step before any step | B stream cases; A shared_ledger; plant shared-ledger-accepted red 2 of 2 | none |
| FR-007 | run.cpp:337-343, runall.cpp:328 | A busy; evidence.run_all_* 7/7; plant run-lock-not-taken red | none |
| FR-008 | F old route plus note | B existing cases unchanged | none |
| FR-009 | no send, key read or spend; stand-in programs | A, B | none |
| FR-010 | planted folders only | A, B | none |
| FR-011 | S:513 stream_lock_not_held | A not_held | none |
| SC-001..005 | as above | A and B Passed (testA2) | none |

End-to-end check (brief rule 3b): A runs `stream hold --lane p1 -- mg_evidence run ...`. The inner run on the held stream is
refused `stream_busy` with nothing written, while a run on stream `o` proceeds. The lock ends with its holder process, so
when the holder is killed the next run can take it. Nothing is sent: stand-in only.

Slip fixed on this branch (a2336a43d3): tools/ledger/process.h shadows the CRT <process.h> in mg_evidence_lib, so
std::thread did not build. lock-check now uses std::async.

Constitution: no provider, key or network use; core change is limited to the budget_journal split (MG-1336). Every change
has a test.
