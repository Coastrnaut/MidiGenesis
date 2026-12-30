# Tasks: Check kept songs and split bundles without joining them

**Input**: Design documents from `specs/1506-mg-1506-evidence-checks-mg-evidence-musician-guard/`
**Tests**: planted cases first (constitution Principle V). Tests are written, not run; a task that runs a test stays open with
"run deferred to the final test run".

## Phase 1: Foundation

- [X] T001 Add `hasSealedName` to `tools/evidence/refusals.h` and `refusals.cpp`, and `bundleVerifyBytes` (faults as data, sealed entries counted) to `tools/evidence/bundle.h` and `bundle.cpp`.

## Phase 2: User Story 1 - Check a split bundle where it lies (P1)

**Goal**: parts and the files inside are checked, nothing is written. **Independent Test**: `evidence.kit_records_bundle_parts`.

- [X] T002 [US1] Write `tests/evidence/kit/records/plant_bundle.cpp` (one folder per planted fault) and the mode `bundle_parts` in `tests/evidence/kit/records.cmake`: clean folder, changed part, missing part, part not listed, no list, unreadable list line, wrong inner file, wrong root, bytes that are no bundle, wrong records beside the bundle, only the hash file, missing folder, and the same files before and after; and a stray file beside the parts that is not reported.
- [X] T003 [US1] Write `tools/evidence/kit/records/bundle_parts.h` and `bundle_parts.cpp` and the option `--bundle` in `tools/evidence/kit/records/integrity.cpp` (FR-001, FR-004..FR-006, FR-008).

## Phase 3: User Story 3 - Sealed folders stay sealed (P1)

**Goal**: sealed names are counted, never named or opened. **Independent Test**: `evidence.kit_records_sealed_names`.

- [X] T004 [US3] Write the mode `sealed_names` in `tests/evidence/kit/records.cmake`: a folder, a list row, a bundle entry and two arguments with a sealed name.
- [X] T005 [US3] Skip and count sealed names and refuse sealed arguments in `tools/evidence/kit/records/integrity.cpp` (FR-007).

## Phase 4: User Story 2 - Check songs against SHA256SUMS (P2)

**Goal**: three list forms, one comparison. **Independent Test**: `evidence.kit_records_sha256sums`.

- [X] T006 [US2] Write the mode `sha256sums` in `tests/evidence/kit/records.cmake`: clean, altered with the same size, missing, not listed, a song index without sizes, a missing list and an unreadable line.
- [X] T007 [US2] Read `SHA256SUMS` and CSV lists with `path` and `sha256` in `tools/evidence/kit/records/integrity.cpp` (FR-002, FR-003, FR-009).

## Phase 5: Registration and evidence

- [X] T008 Register the three tests and the planting program in `tests/evidence/CMakeLists.txt`, add the new source to `tools/evidence/CMakeLists.txt` and three rows to `tests/test-audit.tsv`.
- [X] T009 (2026-12-24: evidence.kit_records_* 3 of 3 Passed in slot-5, testB) Run the tests `evidence.kit_records_*` (quickstart.md). Run deferred to the final test run.

## Dependencies

T001 first; then the stories in order, because they share integrity.cpp; T008 -> T009. MVP: T001..T005.

## Phase 6: Convergence

- [X] T010 End the check with an input error when the walk through a song folder stops early, in `tools/evidence/kit/records/integrity.cpp`, per FR-008 (partial)

## Phase 7: Second review

- [X] T011 [US1] Plant in `tests/evidence/kit/records/plant_bundle.cpp` and check in mode `bundle_parts`: a parts list with only its `whole` line, and one empty part (FR-011).
- [X] T012 [US3] Plant with made-up names and check in mode `sealed_names`: a `whole` line, a `part` line and an unreadable archive entry with a sealed name; a folder link that leaves the kit folder, one to a sealed place, and a bundle folder that is such a link (FR-007, FR-010). A link that cannot be made fails the test.
- [X] T013 [US2] Check in mode `sha256sums`: a file listed twice and an empty list (FR-011).
- [X] T014 Build FR-007, FR-010 and FR-011 in `tools/evidence/kit/records/bundle_parts.cpp`, `integrity.cpp`, `record.h`, `record.cpp` and `tools/evidence/zipstore.cpp`.
- [X] T015 (2026-12-24: evidence.kit_records_* 3 of 3 Passed with the new cases, testB) Run the tests `evidence.kit_records_*` again with the new cases. Run deferred to the final test run.

## Phase 8: Convergence

- [x] T016 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: evidence.kit_records_sealed_names no. 4992 Passed in the gate) Bring evidence.kit_records_sealed_names into the gate (drop `full` or add a gate-scoped case) per FR-007, FR-010 and SC-003 (partial)
- [x] T017 (the same log, evidence.kit_records_bundle_parts no. 4990 Passed) Bring evidence.kit_records_bundle_parts into the gate per FR-001, FR-004..FR-006 and SC-002 (partial)
- [x] T018 (the same log, evidence.kit_records_sha256sums no. 4991 Passed) Bring evidence.kit_records_sha256sums into the gate per FR-002, FR-003, FR-011 and SC-001 (partial)

## Gate 4c review (2026-12-25)

- T016, T017, T018 open: evidence.kit_records_sealed_names, _bundle_parts and _sha256sums are still not in the gate's product run (none appear in gate 4c's log).
