# Tasks: A reply saved before a crash is recovered without a resend (MG-1373)

**Input**: Design documents from `specs/1373-mg-1373-privacy-provider-song-workspace-system-persist/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reply-receipt.md, quickstart.md

**Targeted test regex** (cycle-time rule 2a/2b, after the final `git merge main`):
`^(backlog\.cap_0087\.ac01_reconcile_dispatched_request_crash_r|core\.factory_(run|watch|drills)|cli\.factory_cells|governance\.interface_index)$`
Rule 2c also applies (tests/privacy_provider.cmake changes): `ctest --preset agent-ninja-product`.

**New test**: `backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r` (program `factory_reply_recovery_check`).
**New interface row**: schema `mg.factory.reply_receipt/1` (interface index regenerated). No new CLI command or MCP tool.

**Planted faults** (each must be caught; numbers in brackets are spec scenarios):
- C1 crash after the reply, before the checkpoint: `RunOptions::failWriteAt = 2` on a two-cell planted route; the
  second run must recover cell 1 as `replied` and send only cell 2 (US1).
- C2 crash after dispatch, before any result: planted `sending` record with no reply (US2).
- S1..S6 stale or mismatched output (US3): receipt with another `run_id`; another `cell`; another `attempt`; another
  `request_sha256`; `reply.txt` bytes changed after the receipt; receipt `route_actual` `api` against record `mock`.
  Each must end `uncertain` with `receipt_refused` = `run_id`, `cell`, `attempt`, `request_hash`, `reply_hash`, `route`.
- S7 unreadable receipt (`{` only) -> `receipt_unreadable`; S8 receipt without `reply.txt` -> `reply_hash`;
  S9 joined text changed -> `joined_hash`.
- R1 receipt write fails (`failReceiptWrite`) plus C1: one `receipt_unsaved` event, cell 1 uncertain (old route).
- N1 (must pass): an old folder without receipts behaves exactly as today (uncertain, no `receipt_refused` key).
- Product faults the test must detect: adopting without the hash check (S5 would read `replied`); resending a
  recovered cell (route send count 3 instead of 2); settling spend from the receipt (`spendSoFar` changes).

**Tests**: requested by the ledger acceptance. Planted route and folders only; zero outbound connections.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Merge main into the build slot branch and re-read src/ai/factory/factory_run.cpp (reply save ~741, joined ~753, record rewrite ~794, `writeRecord` seam ~593), src/ai/factory/factory_watch.cpp (`recoverSending` ~184) and include/midigenesis/ai/factory.h (`kRecoverySchema`, `RunOptions`); if MG-1333, MG-1376, MG-1377 or MG-1378 landed first, keep their changes and adjust line references only (gate 4c review 2026-12-25: the work is merged on main; the re-reading is carried out by T003-T016, done at the lines named)
- [x] T002 Search tests/ (file names first, dropping every path containing "holdout") for exact dumps of `recovery.json`; if one compares the whole note, update it in T016 rather than dropping the new `spend` key (gate 4c review 2026-12-25: tests/core_standalone/factory_watch_check.cpp and factory_drills_check.cpp read single fields of recovery.json, none compares the whole note; core.factory_watch and core.factory_drills passed in gate 4c with the spend key present)

## Phase 2: Foundational

- [x] T003 Add to include/midigenesis/ai/factory.h beside `kRecoverySchema`: `inline constexpr const char* kReplyReceiptSchema = "mg.factory.reply_receipt/1";` and `inline constexpr const char* kReplyReceiptFile = "reply-receipt.json";` (MG-1373) (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 and core.factory_drills passed, features-final.log 47/47)
- [x] T004 Add `bool failReceiptWrite = false;` to `RunOptions` in include/midigenesis/ai/factory.h with the comment "test seam: the reply receipt write fails (MG-1373 FR-010)" (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 and core.factory_drills passed, features-final.log 47/47)
- [x] T005 Declare in include/midigenesis/ai/factory.h: `std::string replyReceiptMismatch(const std::filesystem::path& runDir, int cell, int attempt, const Json& record);` with the comment "empty when the saved reply may be adopted; else the first failed check: receipt_unreadable | run_id | cell | attempt | request_hash | reply_hash | joined_hash | route" (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 and core.factory_drills passed, features-final.log 47/47)

## Phase 3: User Story 1 - a saved reply is recovered, checked and not resent (P1)

**Goal**: FR-001..FR-003, FR-009, FR-010. **Independent test**: C1 ends with cell 1 `replied`, one send for cell 1, reply bytes and record unchanged.

- [x] T006 [US1] In src/ai/factory/factory_run.cpp, after the join block and before `rec["class"]`, only when `oc.cls == "ok"`: build the receipt with `schema` kReplyReceiptSchema, `run_id` (only when `runId` is not empty), `cell`, `attempt`, `request_sha256` (same value as the record), `reply_sha256`, `joined_sha256` (only when `joined.txt` was saved), `state` (`held` when `code == "factory.seam_unresolved"`, else `replied`), `route_actual` (`rt.name()`), `mock` (`rt.isMock()`), `model_served`, `usage` {`reported`, `input_tokens`, `output_tokens`}, `written_at`, `written_at_utc`; never the prompt text, reply text or a credential; save it with `saveJson(dir / kReplyReceiptFile, ...)` unless `opt.failReceiptWrite`; on failure `appendEvent(run, now(), "receipt_unsaved", cell->number, attempt, "sending", "factory.io")` and continue to the record rewrite (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 passed; plants adopt-without-hash-check, stale-prior-run-adopted, stale-route-never-adopts each red)
- [x] T007 [US1] Implement `replyReceiptMismatch` in src/ai/factory/factory_watch.cpp: load `attemptDir(runDir, cell, attempt) / kReplyReceiptFile`; check in this order and return the first failure: schema equals kReplyReceiptSchema (`receipt_unreadable`); receipt `run_id` equals record `run_id` with absent equal to absent, and equals `run-id.json`'s `run_id` when that file exists (`run_id`); `cell` (`cell`); `attempt` (`attempt`); `request_sha256` equals the record's (`request_hash`); sha256 of `reply.txt` equals `reply_sha256`, a missing file failing (`reply_hash`); sha256 of `joined.txt` equals `joined_sha256` when named (`joined_hash`); `route_actual` and `mock` equal the record's (`route`); return "" when all pass; read nothing else and send nothing (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 passed; plants adopt-without-hash-check and stale-prior-run-adopted red)
- [x] T008 [US1] In src/ai/factory/factory_watch.cpp `recoverSending`: for each last attempt left `sending` without `recovery.json`, when `reply-receipt.json` exists and `replyReceiptMismatch` returns "", write the note with `state` = the receipt's `state`, `class` `ok`, `code` `factory.recovered_from_disk`, `reply_sha256`, `spend` `unknown_at_bound`, `next_action` "the reply was saved before the runner ended; it was checked and kept (not resent)" and the existing time, pid and epoch fields, and log one `recovered` event; never rewrite `record.json`; keep the return value (cells with a new note) (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 and core.factory_drills passed; plant stale-route-never-adopts red in both)
- [x] T009 [US1] Write tests/core_standalone/factory_reply_recovery_check.cpp part 1 with a planted route and sender in the style of tests/core_standalone/factory_drills_check.cpp:72-160 (in-process, mock, counts sends, no program or connection): C1 with `failWriteAt = 2` and `jobs = 1`, then a second run: cell 1 `cellStates` state `replied`, code `factory.recovered_from_disk`; route sends total 2 (cell 1 once, cell 2 once); `reply.txt` and `record.json` bytes unchanged by the second run; `recovery.json` has `reply_sha256` equal to sha256 of `reply.txt` and `spend` `unknown_at_bound`; `spendSoFar(run, worst)` counts cell 1 at worst both before and after the second run (SC-004); a third opening adds no event (idempotent); the second run's result is `done` with exit code 0 (both cells finished, FR-009); a multi-turn reply whose turns the planted sender returns as two joinable turns is recovered as `replied` with `joined_sha256` checked; a multi-turn reply whose turns could not be joined is recovered as `held`; print the part's checks (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0087.ac01 passed, features-final.log)

## Phase 4: User Story 2 - a crash before any reply stays unknown at its bound (P1)

**Goal**: FR-005..FR-007. **Independent test**: C2 ends uncertain, `spend` `unknown_at_bound`, no send.

- [x] T010 [US2] In src/ai/factory/factory_watch.cpp `recoverSending`, add `"spend": "unknown_at_bound"` to the existing uncertain note; add no `receipt_refused` key when there is no receipt (FR-007) (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 passed, features-final.log)
- [x] T011 [US2] Add part 2 to tests/core_standalone/factory_reply_recovery_check.cpp: C2 (planted `sending` record with `request_sha256`, no reply, no receipt) -> state `uncertain`, code `factory.runner_gone`, `spend` `unknown_at_bound`, no `receipt_refused`, 0 sends for that cell; N1 (an old-format planted record without `run_id` and no receipt) behaves the same; R1 (`failReceiptWrite` with C1) logs exactly one `receipt_unsaved` event and ends cell 1 uncertain (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0087.ac01 passed, features-final.log)

## Phase 5: User Story 3 - a stale or mismatched reply is never adopted (P1)

**Goal**: FR-002, FR-004. **Independent test**: S1..S9 each refused with its named reason, 0 sends.

- [x] T012 [US3] In src/ai/factory/factory_watch.cpp `recoverSending`, when a receipt exists and `replyReceiptMismatch` returns a reason, write today's uncertain note plus `"receipt_refused": <reason>` and `spend`; the saved reply is left on disk untouched and is not adopted (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0087.ac01 passed; plant stale-prior-run-adopted red)
- [x] T013 [US3] Add part 3 to tests/core_standalone/factory_reply_recovery_check.cpp: build each of S1..S9 from a real C1 folder by editing one field or file, then open the folder; each ends `uncertain` with the expected `receipt_refused` and 0 sends; one unedited C1 folder still ends `replied` (0 correct receipts refused, SC-003); print `factory_reply_recovery_check: OK` only when all three parts passed (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0087.ac01 passed, features-final.log)

## Phase 6: Polish & Cross-Cutting

- [x] T014 Register the test in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests factory_reply_recovery_check core_standalone/factory_reply_recovery_check.cpp)`, `target_link_libraries(factory_reply_recovery_check PRIVATE mg_core)`, `mg_apply_flags(factory_reply_recovery_check)`, `add_test(NAME backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r COMMAND mg_core_tests factory_reply_recovery_check)` with `PASS_REGULAR_EXPRESSION "factory_reply_recovery_check: OK"` and `TIMEOUT 300` (slot-6 145e9d7be1, 2026-12-24: registered and run, backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r passed)
- [x] T015 Regenerate tests/resources/generated/reference/interfaces/interface-index.json with `mg_repo_check interface-index --write` (new schema row `mg.factory.reply_receipt/1`, owner MG-1373; add the owner mapping to tests/governance/interface_index/map.json if the generator asks for it) (gate 4c review 2026-12-25: interface-index.json carries mg.factory.reply_receipt/1 and governance.interface_index passed in gate 4c)
- [x] T016 In tests/core_standalone/factory_drills_check.cpp kill-reply drill (~line 371), change the message "the restart: cell 1 uncertain and not resent, cell 2 sent" to "the restart: cell 1 recovered from disk and not resent, cell 2 sent" and add a check that `cellStates` reads cell 1 `replied`; leave the kill-send drill unchanged (slot-6 145e9d7be1, 2026-12-24: core.factory_drills passed, features-final.log)
- [x] T017 If the gate's core filter drops the new test, add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv, kept sorted (gate 4c review 2026-12-25: the gate's steps are configure, build-release and test-product (decision 96); backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r ran and passed in that product run, so no core-filter row is needed)
- [x] T018 Build (`agent-ninja-release`, through the build token, `-j 5`), run the targeted regex and `ctest --preset agent-ninja-product`, and report per story (gate 4c review 2026-12-25: gate 4c build-release passed; backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r, core.factory_drills, core.factory_run and core.factory_watch passed in its product run; per-story table in converge.md)

## Phase 7: Convergence (amendments 001 and 002; written 2026-12-29, open until a build and an outside reader)

- [ ] T019 The song commands read a recovered attempt from its note, receipt and joined-part.json (amendment 001, parts 1-3)
- [ ] T020 Test: the recovered song is built and imported with no send
- [ ] T021 Test: one joined and one unjoinable planted route, no branch on the receipt; a receipt without its joined part is never built
- [ ] T022 A recovered reply that was changed or is missing reads incomplete (amendment 001, part 5)
- [ ] T023 factory accept-join takes a recovered held join, with no send
- [ ] T024 factory record from-cell files a recovered attempt of a non-mock planted route (cli.factory_from_cell)
- [ ] T025 factory.reply_stored and --pay-again (amendment 002, parts 1-3; cli.factory_rerun_stored)
- [ ] T026 The Run page's question for a held song with a kept answer (amendment 002, part 4)
- [ ] T027 The way on in the song commands before a new start (amendment 002, part 6; cli.factory_rerun_stored)

Red on main for T019-T023: factory_reply_recovery_check uses names that main does not have, so main fails to compile it, which proves nothing.
The fault on old code is shown by cli.factory_from_cell (T024) and cli.factory_rerun_stored (T025, T027), which run the real program, and by
nothing else: T021-T023 have no run on old code that shows their fault. test_factory_panel (T026) does not compile on main either, and nothing
else shows that fault: on old code the page reruns a held song with a kept answer without its own question.

## Dependencies & Execution Order

- T001-T002 first; T003-T005 block every story. US1 (T006-T009) before US3's tests (T013 builds on a C1 folder).
- US2 (T010-T011) needs only T008's note writer. T014-T018 last.

## Parallel Example

```text
T006 (factory_run.cpp) beside T007 (factory_watch.cpp)
```

## Implementation Strategy

MVP is US1 (receipt plus adoption). US2 adds the spend label; US3 the refusal reasons. No split is needed.
