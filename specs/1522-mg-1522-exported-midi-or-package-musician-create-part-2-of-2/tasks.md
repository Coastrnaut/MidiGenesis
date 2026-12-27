# Tasks: Guided export with the keyboard alone (MG-1522)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/keyboard-only.md
**Tests**: requested (FR-004): `backlog.cap_0173.ac01_export_dialog_keyboard_only`

## Phase 1: User Story 1 - Export without a mouse (P1)

- [X] T001 [US1] Create tests/gui/test_export_dialog_keyboard.cpp with a planted song that has sections, the dialog shown offscreen, and a Tab walk from exportSongMidi (QTest::keyClick Tab on the focus widget, at most 40 steps, until focus returns) that must reach the 14 stops of data-model.md (report `unreachable: <objectName>` for any missing)
- [X] T002 [US1] In the same file: focus exportFolder, Ctrl+A, type an existing temporary folder with QTest::keyClicks, press Alt+E; require `<folder>/<name>/<name>.mid` and a status starting "Exported "

## Phase 2: User Story 2 - Every control has a name (P1)

- [X] T003 [US2] In the same file: `namingDefects(dialog)` must be empty; planted contrast 1 clears exportExcludeMuted's text and accessible name and requires a defect whose path contains `exportExcludeMuted`; planted contrast 2 sets exportBrowse to Qt::NoFocus and requires the Tab walk to report `unreachable: exportBrowse`

## Phase 3: Polish

- [X] T004 Register `backlog.cap_0173.ac01_export_dialog_keyboard_only` on mg_studio_tests in tests/qt/CMakeLists.txt (offscreen environment, TIMEOUT 300); reconfigure; build mg_studio_tests through the build token; run the test and `^backlog\.cap_0173\.`; run `mg_repo_check test-honesty`
- [X] T005 If the test finds a defect, fix it in src/gui/export_assistant_dialog.cpp and note it here; otherwise record that no product change was needed

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005. MVP: Phase 1.

## Implementation notes (2026-12-22)

- No product change was needed (T005): the dialog's 14 focus stops are reached by Tab, Alt+E sent to the dialog's
  window exports, and the naming scan finds no defect. Export is enabled only once a folder is given, so the test
  types the folder before the walk (spec edge case added).
- Planted contrasts inside the test: a check box without text or name is reported by the scan
  (`exportExcludeMuted`); Browse with no focus is reported as `unreachable: exportBrowse`.
- `^backlog\.cap_0173\.ac01_export_dialog_keyboard_only$` passes (0.65 s, offscreen).
