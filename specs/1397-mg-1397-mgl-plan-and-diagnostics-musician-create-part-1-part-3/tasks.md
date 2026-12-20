# Tasks: Apply a diagnostic's fix in the studio MGL editor (MG-1397)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/apply-fix.md

## Phase 1: Setup

- [ ] T001 Confirm `mg_studio_tests` builds in the slot and `test_mgl_editor` passes before the change (no file change)

## Phase 2: Foundational

- [x] T002 Track `checkedText_` (the text the shown diagnostics were computed from) in `showDiagnostics` in src/gui/mgl_editor.cpp and declare it in src/gui/mgl_editor.h

## Phase 3: User Story 1 - Apply the offered fix (P1)

**Independent test**: planted unknown engine after a non-ASCII comment; Apply fix equals `mgl::applyFix`; the error is gone; one Undo restores the bytes.

- [x] T003 [US1] Add the Apply fix button `mglApplyFix` (accessible name and description, tooltip = rationale) and `fixButton()` accessor in src/gui/mgl_editor.h and src/gui/mgl_editor.cpp
- [x] T004 [US1] Implement `bool applyFix(int row)` in src/gui/mgl_editor.cpp: core `mgl::applyFix` check, byte-to-UTF-16 mapping with `utf16Index`, edits from last to first in one edit block, then `check()`
- [x] T005 [US1] Enable/disable the button on row selection and text changes (enabled iff "a row is selected, its diagnostic has a fix, every edit of that fix is a text edit, and the editor text equals `checkedText_`") in src/gui/mgl_editor.cpp

## Phase 4: User Story 2 - No fix, no action (P2)

- [x] T006 [US2] Refuse with `mgl.editor.no_fix` and `mgl.editor.stale_fix` (status, no change) in src/gui/mgl_editor.cpp

## Phase 5: Test

- [x] T007 Add slot `applyFixAndUndo` to tests/gui/test_mgl_editor.cpp (US1 scenarios 1-4, US2 scenarios 1-2) and register `gui.mgl_editor.apply_fix_and_undo` in tests/qt/CMakeLists.txt (offscreen, timeout)

## Phase 6: Polish

- [ ] T008 Run `test_mgl_editor` (all slots) and `gui.mgl_editor.apply_fix_and_undo` through the test token

## Dependencies

T002 → T003 → T004 → T005/T006 → T007 → T008.

## Implementation strategy

US1 is the MVP; US2 adds the guards in the same function.
