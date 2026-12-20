# Tasks: run-all refuses a closure with a sealed or paid entry (MG-2084)

**Input**: specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard (spec, plan, data-model, contracts/cli.md)
**Tests**: requested by the spec (planted cases, SC-001..SC-003).

## Phase 1: Setup

- [X] T001 Add `status_guard.cpp` to mg_evidence_lib sources in tools/evidence/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Implement the status records reader and classification in tools/evidence/status_guard.h and tools/evidence/status_guard.cpp: `entries` required, each item an object with a string `id`; sealed = `status == "not_run"` and `reason == "holdout_sealed"`; paid = numeric `provider_spend_usd` > 0; a non-number spend or two different records for one id is malformed (exit 3, `evidence.io.status_records`); default file docs/lab/engineering/rounds/round6/results/registry.json under the root, absent default = no records
- [X] T003 Implement `guardIds(records, ids)` in tools/evidence/status_guard.cpp that throws exit 7 `evidence.refused.sealed` (sealed first) or `evidence.refused.paid` with the message `refused: closure holds sealed entries [..] and paid entries [..]; unsealing is an owner decision`

## Phase 3: User Story 1 and 2 - run-all closure guard (P1)

**Goal**: run-all refuses a sealed or paid closure before anything is written.
**Independent Test**: evidence.status_guard_sealed and evidence.status_guard_paid.

- [X] T004 [US1] Add `--status-records` to run-all and call the guard on the closure (`--only` entry and transitive depends_on, else all entries, registry order) after the registry and `--only` are read and before the preflight, the output folder or `--resume` work; skip for `--dry-run`, in tools/evidence/runall.cpp
- [X] T005 [P] [US1] Planted test driver tests/evidence/status_guard/test_status_guard.cpp, case `sealed` (refused with --only E02 and without --only, output folder absent; --only E03 not refused by the guard; another not_run reason not sealed)
- [X] T006 [P] [US2] Case `paid` in tests/evidence/status_guard/test_status_guard.cpp (0.42 refused paid, 0 not paid, sealed wins over paid and the message names both)

## Phase 4: User Story 3 - single-entry run (P2)

**Goal**: run --entry refuses only a sealed or paid entry itself.
**Independent Test**: evidence.status_guard_single.

- [X] T007 [US3] Add `--status-records` to `run` and guard the entry alone after the entry id is validated and before the output folder, in tools/evidence/run.cpp (and its option table)
- [X] T008 [US3] Case `single` in tests/evidence/status_guard/test_status_guard.cpp (E01 sealed refused with its out folder absent; E02 depending on sealed E01 not refused by the guard)

## Phase 5: Polish

- [X] T009 Case `malformed` in tests/evidence/status_guard/test_status_guard.cpp (missing named file, non-numeric spend, conflicting duplicate: exit 3 evidence.io.status_records)
- [X] T010 Register evidence.status_guard_{sealed,paid,single,malformed} in tests/evidence/CMakeLists.txt (exit-code tests, LABELS evidence) and add core-step dropped-list rows if the core filter drops them (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [X] T011 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if the new options change it, and run governance.interface_index and governance.r6_test_honesty
- [X] T012 Build mg_evidence and the driver, run the targeted tests and the existing run-all/run tests (evidence.run_preflight*, r6 pipeline run-all tests)

## Dependencies

T001 → T002 → T003 → (T004, T007) → tests T005/T006/T008/T009 → T010 → T011 → T012. US1/US2 share T004; US3 is independent of US1 once T003 is done.

## Parallel Example

T005, T006 and T009 edit one driver file in separate functions; write them together after T004 and T007.

## Implementation Strategy

MVP is US1 (sealed closure refusal); US2 adds the paid rule with no new code path; US3 adds the entry guard.

## Phase 6: Convergence

- [ ] T013 Load the dated sealed list (default under --root, `--sealed-list FILE`) and seal its ids, failing closed with exit 7 `evidence.refused.sealed_list`, in tools/evidence/status_guard.{h,cpp}, tools/evidence/runall.cpp and tools/evidence/run.cpp per FR-001, FR-009 (missing)
- [ ] T014 Add evidence.status_guard_list (planted copy of the committed list: E43/E63 refused, E01 allowed; missing, folder, non-JSON, wrong schema or reason, bad ids and no default list all refuse) in tests/evidence/status_guard/test_status_guard.cpp and tests/evidence/CMakeLists.txt, and plant an empty list in the existing guard tests' roots per FR-009, SC-001, SC-002 (missing)
- [ ] T015 Pass the driving tree's sealed list to the run-all started by `mg_evidence cleanroom` in tools/evidence/cleanroom.cpp per FR-009 (missing)
- [ ] T016 Give every existing planted root that runs a guarded run-all or run a sealed list (tests/harness, tests/r6, tests/evidence planters) so they keep passing per FR-008 (partial)
