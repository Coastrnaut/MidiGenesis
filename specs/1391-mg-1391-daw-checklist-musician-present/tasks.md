# Tasks: The import checklist says what a recorded REAPER import showed

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this
build phase.

## Phase 1: Setup

- [X] T001 Create `tests/daw/records/reaper-import-2026-12-01.json` with the fields and values of data-model.md

## Phase 2: Foundational

- [X] T002 Add `DawImportRecord` and `recordedDawImport()` to `include/midigenesis/export/production_midi.h`

## Phase 3: User Story 1 - Know what has been seen and what has not (P1)

**Goal**: an honest record paragraph. **Independent test**: read the checklist of any export.

- [X] T003 [US1] Write the constants and the paragraph of contracts/checklist-record.md into `dawImportChecklist` in `src/export/production_midi.cpp` (FR-001..FR-004, FR-007)

## Phase 4: User Story 2 - Text and record cannot drift apart (P2)

**Goal**: drift fails a test. **Independent test**: `governance.daw_checklist_record`.

- [X] T004 [US2] Write `tests/core_standalone/daw_checklist_record_check.cpp`: read the facts from a real checklist, compare every field with the summary ("`checks` is compared as an ordered list. An unknown or missing field fails the test."), check the guide's row, all boxes empty, no other DAW claimed, and four planted changes (version, date, a check added, a check removed)
- [X] T005 [US2] Register `governance.daw_checklist_record` in `tests/daw/CMakeLists.txt` and add its row to `tests/governance/dispositions.json`

## Phase 5: Polish

- [X] T006 [P] Point `docs/lab/reference/production/daw-import-checklist.md` to the record summary and the paragraph
- [X] T007 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T008 Compile `midigenesis` and `mg_core_tests` without warnings
- [ ] T009 Run `governance.daw_checklist_record` and `governance.r8_dispositions` (left to the final test run). Open: governance.daw_checklist_record Passed 2026-12-24 in slot-6 at c93af93fd8 (C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log), but no test named governance.r8_dispositions is registered in this tree (`ctest -N -R dispositions` lists only evidence.r8_sources_dispositions), so the second half cannot run

## Dependencies

T001 and T002 before T003; T003 before T004; T004 before T005; T008 after all code; T009 last.

## Parallel example

T006 touches a document only.

## Implementation strategy

User Story 1 is the visible text; User Story 2 guards it and ships in the same change.

## Gate 4c review (2026-12-25)

- T009 stays open: governance.daw_checklist_record passed in gate 4c, but no test named governance.r8_dispositions is registered, so the second half cannot be shown.
