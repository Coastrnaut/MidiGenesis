# Tasks: Open a finding in the piano roll and return with Alt+Left

**Input**: Design documents from `specs/3113-mg-3113-c-r-g-0003/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/open-finding.md

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `gui.finding_opens_in_roll` in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - Look at a finding and come back (P1)

**Goal**: Enter on a finding shows its bar; Alt+Left returns.
**Independent Test**: a song with one finding at bar 40, the roll at bar 2 and zoom 1/4.

- [ ] T002 [US1] Write slot `opensInRollAndReturns` in tests/gui/test_finding_audition.cpp: open by key and by double-click, bar 40, Alt+Left, song, undo and redo, selection, a finding without a place (SC-001, SC-002, FR-005)
- [ ] T003 [US1] Add `openSelected()` and the signal `openRequested` with the list description in src/gui/finding_audition_panel.h and src/gui/finding_audition_panel.cpp (FR-001, FR-005, FR-006)
- [ ] T004 [US1] Add `showPlace()` in src/gui/studio_shell.h and src/gui/studio_shell.cpp: record the view shown now, then show track and bar (FR-002 to FR-004)

## Phase 3: Polish and proof

- [ ] T005 Build and run `^(gui\.finding_opens_in_roll|gui\.critique\.finding_audition.*|backlog\.cap_0570\..*)$`
- [ ] T006 Planted fault: skip recording the earlier view in src/gui/studio_shell.cpp; record the failing line in specs/3113-mg-3113-c-r-g-0003/evidence/results.md, then remove the plant and rerun (SC-003)

## Dependencies

T003 and T004 before T005; T006 last. No [P] marks: one small chain.

## Implementation Strategy

One story.
