# Tasks: Originality screen in the studio (MG-3808)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/originality-page.md

## Phase 1: Setup

- [X] T001 Move the reading of one reference file from src/cli/studio/studio_screen.cpp to include/midigenesis/workspace/screen_reference.h and src/workspace/screen_reference.cpp; the messages and codes of the command stay the same

## Phase 2: User Story 1 - choose references and run the screen (P1)

**Independent test**: `backlog.r8_360.ac10_studio_reference_picker`

- [X] T002 [US1] Write the test in tests/gui/test_originality_panel.cpp with the real window: run is off without a reference; an approved reference without an approver is refused; a planted reference with approver is added, the screen runs, the page shows "hit", both places, the version, the approver, the rates and their basis; the song is unchanged; after an edit the result is marked as old
- [X] T003 [US1] Create src/gui/originality_panel.h and src/gui/originality_panel.cpp with the controls and object names of contracts/originality-page.md; the approval "approved" gives the provenance "approved:<name>"
- [X] T004 [US1] Add the panel as the tab "Originality" in src/gui/evaluation.h and src/gui/evaluation.cpp

## Phase 3: User Story 2 - the export has the same screen (P1)

**Independent test**: `backlog.r8_360.ac11_studio_export_screen_file`

- [X] T005 [US2] Write the test in tests/gui/test_originality_panel.cpp: `exportBundleTo` of the window and `exportBundle` of the core give the same bytes in originality_screen.json, with and without references
- [X] T006 [US2] Pass the chosen references in `exportBundleTo` in src/gui/mainwindow.cpp

## Phase 4: Polish

- [X] T007 Register the two tests in tests/qt/CMakeLists.txt with the offscreen platform, and add the rows that the interface checks ask for
- [ ] T008 Build mg_studio_tests and run the two tests, the evaluation, accessibility and inventory tests and the screen tests of the command
- [X] T009 Take each rule out once, see its test fail and record it in specs/3808-mg-3808-originality-screen-studio-references-and-export/quickstart.md

## Dependencies

MG-3806 and MG-3807 first; T001 -> T003 -> T004 -> T006; T007 to T009 last.

## Implementation strategy

Story 1 gives the page; story 2 is one line in the window and its test.
