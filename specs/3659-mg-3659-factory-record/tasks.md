# Tasks: Song factory per-song record (MG-3659)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested (core.factory_record, cli.factory_record)

## Phase 1: Setup

- [X] T001 Declare the header and event types, EventInput, RecordProblem, the state names and the API in include/midigenesis/orchestration/factory_record.h

## Phase 2: Foundational

- [X] T002 Implement the canonical hashing, the time stamps (UTC `YYYY-MM-DDTHH:MM:SSZ` and EST `-05:00`), the secret scan (`sk-ant-`, or key/token/secret followed by 40+ [A-Za-z0-9_-]; sha256 fields exempt) and the path rule (relative only; no `..`, no record.json or events.jsonl) in src/orchestration/factory_record.cpp

## Phase 3: User Story 1 - Record before the send (P1) MVP

- [X] T003 [US1] Implement validateHeader (required fields incl. route-specific cli/api; purpose study|pilot|smoke|dev; tools "none") and writeHeader (write-once, `factory.record_exists`, atomic) in src/orchestration/factory_record.cpp
- [X] T004 [US1] Implement appendEvent (kind data rules incl. send attempt/parent/critic, result failure digest, override rule; seq, prev, own sha256; before from the last after or `absent`, after from disk; one line, flushed) and readRecord, deriveState in src/orchestration/factory_record.cpp

## Phase 4: User Story 2 - Change events and the checker (P1)

- [X] T005 [US2] Implement checkRecord: schema, chain (seq, prev, own hash, cut line, send while open), mismatch, unrecorded, secret in src/orchestration/factory_record.cpp
- [X] T006 [US2] Write tests/core/test_factory_record.cpp (core.factory_record): write-once, crash after send = uncertain, failure digest, unrecorded hand edit, unnamed file, deleted/reordered/edited/cut event, override without rule, bad path; register in tests/core/CMakeLists.txt

## Phase 5: User Story 3 and 4 - Study rule and secrets (P1)

- [X] T007 [US3] Add the study rule (`factory.record_not_study` for purpose ≠ study or mock true) to checkRecord and its cases to tests/core/test_factory_record.cpp
- [X] T008 [US4] Add secret refusals at write and at check, and their cases, to src/orchestration/factory_record.cpp and tests/core/test_factory_record.cpp

## Phase 6: CLI

- [X] T009 Add `factory record init|event|check|show` to src/cli/factory_cli.cpp
- [X] T010 Write tests/cli/factory_record.cmake (cli.factory_record) and register it in tests/cli/CMakeLists.txt

## Phase 7: Polish

- [X] T011 Document `factory record` in docs/cli/README.md
- [X] T012 Build; run core.factory_record and cli.factory_record plus the factory tests of the touched area

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006-T008 → T009 → T010 → T012. T011 can be done at any time.

## Phase 8: Convergence

- [ ] T013 Plant a secret into a written events.jsonl line and assert checkRecord reports factory.record_secret in tests/core/test_factory_record.cpp per SC-001 (partial)
- [ ] T014 Add pilot and dev records to the study-rule cases (refused with factory.record_not_study) in tests/core/test_factory_record.cpp per SC-004 (partial)
