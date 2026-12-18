# Tasks: Song factory parity proof against the 400 (MG-3666)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/factory-parity.md
**Gate**: implementation (T003 onward) starts only when MG-3656 is on proto/1217.

## Phase 1: Setup

- [ ] T001 Synthetic catalogue in tests/fixtures/factory/parity/ (dev-fixture charts only): status.tsv with planted agree, differ, override, import and missing rows; overrides.tsv; harness-reason map reasons.json
- [ ] T002 [P] Fake 200-cell plan and expected record in tests/fixtures/factory/parity/fake200/ (reply kinds per cell; counts)

## Phase 2: Foundational

- [ ] T003 Declare ParityOptions, parity() and statusRows() in include/midigenesis/orchestration/factory_parity.h

## Phase 3: User Story 1 - re-judge the 400 (P1)

- [ ] T004 [US1] Status reading by header (number, state, reasons, folder; `factory.parity_status_column`) in src/orchestration/factory_parity.cpp
- [ ] T005 [US1] Re-judge each chart through postReply (kind rebuild, judge-400) into scratch folders under the run folder; compare outcomes, overrides, imports, missing; MIDI digest in src/orchestration/factory_parity.cpp
- [ ] T006 [US1] Totals, sorted rows, body sha256, out-path refusals (`factory.parity_out_path`) in src/orchestration/factory_parity.cpp
- [ ] T007 [US1] `midigenesis factory parity` in src/cli/factory_post_cli.cpp (usage, exit 0/5/2/3)
- [ ] T008 [US1] tests/core_standalone/factory_parity_check.cpp: planted rows reported exactly, repeat byte-identical, refusals; register `core.factory_parity`

## Phase 4: User Story 2 and 3 - 200 fake cells, no real calls (P1)

- [ ] T009 [US2] tests/cli/factory_parity_fake200.cmake: plan 200 cells, run the MG-3656 runner with the fake claude at 12 jobs, resume after the usage stop, compare the record with the expected record; register `cli.factory_parity_fake200`
- [ ] T010 [US2] `--fake-run RECORD` in factory parity: read the runner's record into `fake_run` with differences
- [ ] T011 [US3] Refusal case: an API-key variable set or a non-fake claude refuses; report shows backend fake and real_calls 0

## Phase 5: Polish

- [ ] T012 [P] docs/cli/README.md: command and report
- [ ] T013 Build Release; run `^core\.factory_parity$|^cli\.factory_parity_fake200$|^core\.factory_|^cli\.factory_`
- [ ] T014 Operator proof on the 400 (outside CTest): report hash into the ledger evidence

## Dependencies

T001/T002 → T003 → T004 → T005 → T006 → T007/T008; T009 → T010 → T011 (after MG-3656); T012 any time; T013 then T014.
MVP: US1 (T001-T008).
