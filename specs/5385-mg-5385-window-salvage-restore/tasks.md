# Tasks: Salvage restore in the window (MG-5385)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/salvage-window.md](contracts/salvage-window.md), [quickstart.md](quickstart.md)

**Tests**: required, written before the code. [red: ...] says without what a test must fail. No new project or package, so there is no setup phase.
A box is ticked from a build or test log, by its path.

Depends on the salvage of MG-1641 (`salvageAsNewWorkspace`, `storedSalvageReport`).

## Phase 1: Foundational

- [ ] T005 Question, report text and report window in src/gui/salvage_dialog.cpp and src/gui/salvage_dialog.h; "= saved + the same as before + lost"; the lost versions "in the order of the numbers"

## Phase 2: User Story 1 - a way on after a refusal (P1)

**Independent test**: `backlog.mg_5385.refused_restore_offers_salvage`

- [ ] T001 [US1] Test `backlog.mg_5385.refused_restore_offers_salvage` in tests/gui/test_mg5385_salvage_window.cpp [red: today's restore message]
- [ ] T011 [US1] The notice of a damaged song names File > Salvage Damaged Song (FR-008): `damagedNewestReadOnly` in tests/gui/test_mg4049_damaged_song_guard.cpp [red: today's notice]
- [ ] T006 [US1] `restoreInteractive`, `salvageInteractive` and File > Salvage Damaged Song in src/gui/mainwindow.cpp; the notice of a damaged song

## Phase 3: User Story 2 - know what was lost (P1)

**Independent test**: `backlog.mg_5385.report_names_what_was_lost`, `backlog.mg_5385.report_by_keyboard`

- [ ] T002 [US2] Test `backlog.mg_5385.report_names_what_was_lost` in the same file, the text by hand, twice [red: without the window]
- [ ] T004 [US2] Test `backlog.mg_5385.report_by_keyboard` in the same file [red: without the window]
- [ ] T007 [US2] `StudioDocument::salvageReport` in src/gui/document.cpp and File > Salvage Report in src/gui/mainwindow.cpp

## Phase 4: User Story 3 - nothing is made worse (P1)

**Independent test**: `backlog.mg_5385.refused_salvage_leaves_nothing`; T001 and T002 compare the bytes of the damaged file

- [ ] T003 [US3] Test `backlog.mg_5385.refused_salvage_leaves_nothing` in the same file [red: without the window]

## Phase 5: Polish

- [ ] T008 The new actions in tests/cli/studio/audit/coverage-map.json and tests/cli/studio/parity/parity-map.json; docs/guides/professional.md
- [ ] T009 The tests of the restore, the backup and the damaged song run again (test_studio_backup, test_restore_upgrade_copy, `backlog.mg4049.*`)
- [ ] T012 [US2] Test `missingVersionsAreNamedAsFarAsKnown`, then `salvageReportText` in src/gui/salvage_dialog.cpp: a version whose row is gone
  (MG-1641 T012) is listed with what is still known; a last line says when that is not everything (FR-004)
- [ ] T013 [US2] Test `everyLineOfTheReport`, then `salvageReportText`: records that can't be read, more that may be missing, the author and the time of the saved versions, and a row that can't be read and tells no number
- [ ] T010 The planted faults of SC-004 as patches, not run without the owner's approval

## Dependencies

Tests T001 to T004 and T011 first (red), then T005 -> T006 -> T007 -> T008 -> T009. MVP: US1 with the report of US2 right after the salvage.
