# Tasks: A missing reply is shown incomplete after a restart, and nothing is resent (MG-3386)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/cell-state.md](contracts/cell-state.md)
**Tests**: requested by the spec (SC-001..SC-003).

CTest regex: `^(core\.factory_run|core\.factory_cells|core\.factory_watch|core\.factory_interleave|cli\.factory_cells|cli\.factory_status_live|backlog\.mg3031\.ac01_attempt_take_links)$`
Planted faults: "completed" (a deleted reply still read as `replied`) and "resend" (any send on the reopened
folder); each makes `core.factory_run` fail. No golden changes.

## Phase 1: Setup

- [x] T001 Read `cellStates`, the work list and the end-of-run block of src/ai/factory/factory_run.cpp, `needsPerson` in src/ai/factory/factory_watch.cpp, and the scripted-mock cases of tests/core_standalone/factory_run_check.cpp (how a run folder and its send count are made). (gate 4c review 2026-12-25: the reading is carried out by T002-T005, done and passed)

## Phase 2: User Story 1 - a missing reply is incomplete (P1)

**Independent test**: SC-001.

- [x] T002 [US1] In `cellStates` (src/ai/factory/factory_run.cpp), after the sending, live and recovery rules: for state `replied` or `held` with a record `reply_sha256`, read `attempt-N/reply.txt`; absent → state `incomplete`, code `factory.reply_missing`, class `incomplete`, next action "the reply file is missing; factory rerun --cell N makes a new attempt"; unreadable or sha256 differs → `factory.reply_differs`, "the reply file was changed; factory rerun --cell N makes a new attempt". No write of any kind. (slot-6 145e9d7be1, 2026-12-24: built; core.factory_run and cli.group1_reply_e2e passed; plant completed red in both)
- [x] T003 [US1] End of run: count `incomplete` as open; message "N cells are pending, uncertain, refused, failed or incomplete; rerun them only with `factory rerun`" (state `incomplete`, code `factory.uncertain`, exit 3) in src/ai/factory/factory_run.cpp; `needsPerson` in src/ai/factory/factory_watch.cpp adds `incomplete`; the state comment in include/midigenesis/ai/factory.h names it. (slot-6 145e9d7be1, 2026-12-24: built; core.factory_run and cli.group1_reply_e2e passed, the e2e checks the message)
- [x] T004 [US1] Cases in tests/core_standalone/factory_run_check.cpp: `reply_missing` (scripted run, cell 1 replied, delete its reply.txt: incomplete with the code and advice, run status not done; planted fault "completed"), `reply_differs` (one byte changed), `held_missing` (a held record whose reply is deleted is incomplete too), `reply_present` (stays replied, status bytes equal to the reading before the change); folder file list and mtimes unchanged by the reads. (slot-6 145e9d7be1, 2026-12-24: core.factory_run passed, features-final.log)

## Phase 3: User Story 2 - reopening sends nothing (P1)

**Independent test**: SC-002.

- [x] T005 [US2] Case `reopen_no_send` in factory_run_check.cpp: three cells (one attempt left sending, one replied then its reply deleted, one replied); run the runner again on the folder with the scripted mock; assert 0 sends, attempt numbers unchanged, run `incomplete`, exit 3, the run message counting 2 open cells, and the status of cells 1 and 2 naming `factory rerun --cell 1` and `--cell 2`; planted fault "resend". (slot-6 145e9d7be1, 2026-12-24: core.factory_run passed; plant resend red)

## Phase 4: Polish

- [x] T006 `ctest -N -R` with the regex (not empty), then the regex through the test token; record both planted-fault lines. (slot-6 145e9d7be1, 2026-12-24: regex ran 47 tests, all passed; plants completed and resend each red in core.factory_run and cli.group1_reply_e2e)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006.
