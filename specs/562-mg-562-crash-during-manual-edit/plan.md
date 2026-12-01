# Implementation Plan: MG-562 Crash during manual edit

**Branch**: `worktree-agent-a1f399a845d2cfd9a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`fault_edit_child` drives the studio document through its public API only (`attachWorkspace`, `setAutosaveOptions`
500/2000 ms like the studio window, `setComposition`, `beginPreview`, `flushAutosave`, `saveBadge`, `hasPendingEdits`,
`comp`) on a real song folder (offscreen platform). It stores the seed and an acknowledged edit A, then stops at: a drag
preview B, a pending edit C inside the debounce window (no event loop runs), C after 2600 ms of event processing, every
statement of C's write transaction (statement hook on the document's own store; dry run counts them), or after C was
stored. `test_crash_during_manual_edit` kills and reopens through the studio; the edit oracle requires the expected music
(score hash), version count, locks and locked material; the helper's report at kill time shows whether the lost work was
marked unsaved. Sensitivity: lost acknowledged edit, duplicated version, changed lock.

## Technical Context

**Language/Version**: C++20, MSVC
**Primary Dependencies**: MG-558 harness; mg_gui StudioDocument (public API; no change to src/gui/document.*: another
agent edits its undo grouping); MG-342 autosave; MG-337 badge; mg_workspace_qt statement hook
**Storage**: real SQLite song folders
**Testing**: `test_crash_during_manual_edit` (RUN_SERIAL, offscreen, TIMEOUT 900) + `fault_edit_child` (QApplication,
offscreen inherited from the test environment)
**Constraints**: no window on screen, no Debug build, -j 6 (host memory), no product change expected

## Constitution Check

All pass, as MG-558 (offline, no provider, real file and independent reopen, red log first, labelled process-kill
simulation).

## Project Structure

```text
tests/fault/fault_edit_child.cpp              # drag | debounce | debounce-elapsed | commit <k> <phase> | count | acked
tests/fault/test_crash_during_manual_edit.cpp
tests/fault/fault_harness.h                   # StudioReopen.scoreHash, runToExit
tests/fault_injection.cmake                   # + fault_edit_child, test_crash_during_manual_edit
docs/round3/research/mg-562-crash-during-manual-edit.md
```

Phase 0/1: [research.md](research.md), [data-model.md](data-model.md), [contracts/kill-points.md](contracts/kill-points.md),
[quickstart.md](quickstart.md). Post-design Constitution Check unchanged.
