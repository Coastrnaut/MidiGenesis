# Implementation Plan: Apply a diagnostic's fix in the studio MGL editor (MG-1397)

**Branch**: `feat/g010-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

`MglEditorPanel` (src/gui/mgl_editor.cpp) gets an Apply fix button (`mglApplyFix`) and `applyFix(int row)`. The diagnostics
it shows already carry the core's MG-750 fixes (`mgl::checkPlan` calls `attachFixes`). The panel remembers the text its
diagnostics were computed from; the button is enabled only for a selected row whose diagnostic has a text fix and only
while the text is unchanged. Applying first checks the fix with the core (`mgl::applyFix` on the UTF-8 text, which refuses
overlapping or out-of-range edits), then maps each edit's byte range to editor positions with the panel's existing
UTF-8/UTF-16 index and replaces the ranges from last to first inside one `QTextCursor` edit block (one undo step), then
runs `check()` at once. No compile, no commit.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio only) | **Primary Dependencies**: mg_core `mgl/fixits.h`, `mgl/editor.h`
**Testing**: `gui.mgl_editor.apply_fix_and_undo` = `mg_studio_tests test_mgl_editor applyFixAndUndo` (offscreen)
**Constraints**: core unchanged and Qt-free; the existing editor tests keep passing.

## Constitution Check

- Qt-free core: the change is in src/gui only. PASS.
- Studio 2.0 human control: the person chooses the fix; nothing is compiled or committed; Undo restores. PASS.
- Accessibility (Round 3 rules): button with accessible name/description, keyboard reachable. PASS.

## Project Structure

```text
src/gui/mgl_editor.h, src/gui/mgl_editor.cpp   # button, applyFix(row), checked-text tracking
tests/gui/test_mgl_editor.cpp                  # applyFixAndUndo slot
tests/qt/CMakeLists.txt                        # gui.mgl_editor.apply_fix_and_undo registration
```

## Complexity Tracking

None.
