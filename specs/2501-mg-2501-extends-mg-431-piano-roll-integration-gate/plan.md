# Implementation Plan: MG-2501 Piano roll edit announcements

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`AlertKind` (src/gui/accessible_alerts.h:19) gains `RollEdit`; `AlertCenter::post` (accessible_alerts.cpp:20-25) treats it like AiChange (the repeat guard is cleared, so every edit is announced), and `last_[5]` becomes `last_[6]`. `LayeredRollEditor` (src/gui/pianoroll_edit.h) gains a signal `editCommitted(QString undoLabel)` emitted after `doc_->apply` succeeds with the undo label it passed: in `submit` (pianoroll_edit.cpp:386-398, note edits and edits made while every track is briefly editable; the `describeEdit` text) and in the expression path (pianoroll_edit.cpp:375-384; `edit.label()`); the scoped undo handler (pianoroll_edit.cpp:41-48) emits it with its status text. Refusals already leave the widget as `LayeredRollWidget::editRefused(code, message)` (pianoroll_raster.h:323, emitted at pianoroll_raster.cpp:347, 358, 879, 1031, 1170). One helper `connectRollAnnouncements(LayeredRollEditor*, LayeredRollWidget*, AlertCenter*)` (declared in pianoroll_edit.h, so the gate test can call it without a MainWindow) makes the connections; StudioShell (studio_shell.cpp:572 editor, 599 refusal hook) and AuxWindow (aux_window.cpp:48) call it. It connects `editCommitted` to `alertCenter()->post(RollEdit, Polite, text)` and `editRefused` to `post(RollEdit, Assertive, message)` through `MainWindow::alertCenter()` (mainwindow.h:254). AlertCenter already announces only while an accessibility client is active and always shows status text.

## Edit path and song kinds

The roll's edit path is unchanged: gesture -> `LayeredRollWidget` -> `LayeredRollEditor::submit` (EditSink) -> `roll::validateEdit` / `roll::applyEdit` (include/midigenesis/pianoroll/edit.h:115) inside `StudioDocument::apply` (src/gui/document.h:69). In a song workspace `apply` commits a revision through the workspace service (`commitEdit`, document.cpp:383); in a classic .mgproj song it pushes an undo step only. The announcement is raised after `apply` returns and reads no song state, so both song kinds are covered and neither changes; no lock or guard is added (classic .mgproj hand edits still skip region locks until MG-3928).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (QAccessibleAnnouncementEvent on Qt 6.8+, name-change fallback, existing in AlertCenter)
**Testing**: new slot `announcesEdits` in tests/gui/test_layered_roll_gate.cpp (the MG-431 gate fixture), registered as backlog.r8_228.ac01; tests/gui/test_accessible_alerts.cpp gets a RollEdit repeat case
**Constraints**: no focus move; no song change; announcements only with an active client
**Scale/Scope**: about 1.5 h, no split

## Constitution Check

- Accessibility (announcement without focus move, status text for everyone): PASS
- Song data unchanged; no new lock: PASS
- Offline, no provider in tests: PASS
Re-check after design: PASS.

## Project Structure

```text
src/gui/accessible_alerts.h/.cpp      # RollEdit kind
src/gui/pianoroll_edit.h/.cpp         # editCommitted signal
src/gui/studio_shell.cpp, src/gui/aux_window.cpp  # connections
tests/gui/test_layered_roll_gate.cpp, tests/gui/test_accessible_alerts.cpp
tests/qt/CMakeLists.txt               # backlog.r8_228.ac01
```

## Complexity Tracking

None.
