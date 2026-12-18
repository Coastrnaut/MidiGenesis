# Tasks: Factory song record v2 (mg.factory.song/2)

**Input**: specs/3689-mg-3689-factory-song-record-v2/ (spec.md, plan.md, data-model.md, contracts/cli.md)
**Tests**: required by the ledger acceptance (planted tests with the fake claude and mock routes).

## Phase 1: Setup

- [X] T001 Add `kSongSchemaV2`, `RecordCheck::flags`, `resultFromAttempt` declarations in include/midigenesis/orchestration/factory_record.h and `PostOptions::trace` in include/midigenesis/orchestration/factory_post.h

## Phase 2: Foundational

- [X] T002 Branch `validateHeader` on schema in src/orchestration/factory_record.cpp: version 1 path unchanged; version 2 adds "build.binary_sha256 (sha256)", "build.gated true or false; true needs build.gate_ref", "protocol_sha256 sha256 or null", optional order {seed whole number, position from 1, order_sha256 sha256}, purpose conformance, route none (no cli/api block; study refuses none)

## Phase 3: User Story 1 - served model (P1)

- [X] T003 [US1] Version 2 result data rules in src/orchestration/factory_record.cpp: served_model non-empty text with served_by required together; requested_model, attempt_record_sha256 (sha256) and order optional
- [X] T004 [US1] Implement `resultFromAttempt(header, attempt, namedFiles)` in src/orchestration/factory_record.cpp: refuses factory.record_attempt (schema not mg.factory.attempt/1 or no reply) and factory.record_attempt_mismatch (mock, cell, order, reply hash not among named files)
- [X] T005 [US1] `factory record event --attempt FILE` in src/cli/factory_cli.cpp (exit 2 usage with --data, another kind or a version 1 record; 3 unreadable; 5 refusal)
- [X] T006 [US1] Study rule factory.record_no_served_model in `checkRecord` (src/orchestration/factory_record.cpp)

## Phase 4: User Story 2 - build and protocol (P1)

- [X] T007 [US2] Study rule factory.record_no_protocol in `checkRecord` (src/orchestration/factory_record.cpp)

## Phase 5: User Story 3 - route none, conformance (P2)

- [X] T008 [US3] Refuse a send in a route none record at append and in check (factory.record_route_none) in src/orchestration/factory_record.cpp

## Phase 6: User Story 4 - trace state (P2)

- [X] T009 [US4] Post-step trace in src/orchestration/factory_post.cpp: read and schema-check `PostOptions::trace` (factory.post_trace, before any write); for version 2 records add trace {state none|pending|recorded, sha256} to the chart event; `factory post --trace FILE` in the CLI post command
- [X] T010 [US4] Trace state tracking in `checkRecord` (latest chart event; a step named trace resolves it) and study rule factory.record_trace_pending

## Phase 7: User Story 5 - hand edits and overrides (P2)

- [X] T011 [US5] Refuse hand_edit and override at append in version 2 study records (factory.record_study_edit); check reports them; flags for other version 2 records; check and show print `flag` lines in src/cli/factory_cli.cpp

## Phase 8: Tests and User Story 6 (P3, order and version 1)

- [X] T012 [P] [US6] New tests/core_standalone/factory_record_v2_check.cpp plus core.factory_record_v2 in tests/core/CMakeLists.txt: planted routes through runFactory (served model differs from requested; none reported; interleaved order stamp), every refusal code of FR-002..FR-009, version 1 unchanged
- [X] T013 [P] [US1] Version 2 CLI cases in tests/cli/factory_record.cmake and a fake claude model_swap import case in tests/cli/factory/test_factory_cli_route.cpp

## Phase 9: Polish

- [X] T014 docs/cli/README.md: version 2 record section; build and run the targeted tests of quickstart.md

## Dependencies

T001 → T002 → (T003..T011 in order; same files) → T012, T013 (parallel) → T014. MVP: T001..T006 with T012's served-model cases.

## Phase 10: Convergence

- [ ] T015 Add version 2 post-step cases to tests/cli/factory_post.cmake: first post gives trace none, repair without --trace gives pending (study check refuses), --trace with an mg.edit.trace/1 file gives recorded with its sha256, another schema is factory.post_trace with nothing written, version 1 events carry no trace per US4/AC1-AC4, SC-003 (partial)
- [ ] T016 Add a planted log case to tests/core_standalone/factory_record_v2_check.cpp: a send in a route none log and a hand edit in a study log, written by hand with a valid chain, reported by checkRecord per FR-006, FR-008 (partial)
