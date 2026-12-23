# Implementation Plan: A song that did not close normally is asked about from every door (MG-4350)

**Branch**: `feat/mg-4350-recovery-every-door` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Three small moves, each in a function of its own.

1. **One question for every door.** `MainWindow`'s constructor installs the MG-346 question (today inline at
   mainwindow.cpp:148-172, only when `workspaceDir` is set) through a new `installRecoveryQuestion()`, whenever
   `workspaceRecoveryPrompt` is on, before the start-up open. Every attach of that window's document then asks: the
   start with the song, the start screen's recent song, and the New Song ways (their folders
   are new and scan clean, so they are not asked).
2. **One set of after-open steps for every door.** `StudioDocument::attachWorkspace` emits a new signal
   `workspaceAttached()` once at the end of a successful attach (after MG-4349's question and the MG-4049 busy guard,
   agreed with agent a45ab8de59e4ba1fb). `MainWindow` connects it to a new `afterSongAttached()` that holds the steps
   moved out of `openSongWorkspace` (plan text, composer session restore, autosave options and checkpoint interval,
   recovery summary, storage warning, save badge, backups). `openSongWorkspace` keeps its progress dialog and its
   messages; the damage notice (`announceSongDamage`) moves with the steps.
3. **Open on the branch the window last showed.** `StudioDocument::switchBranch` remembers the branch it shows as a view
   preference of the song (scope `studio.window`, key `shownBranch`, the branch id; written only by the studio, never for
   a read-only song). `attachImpl` attaches that branch when it exists and is not archived, else main (file-local
   `shownBranch()`; main for a damaged song as MG-4049 decided). Checkpoints are not used: other writers make them
   (src/workspace/commands.cpp:173, plan_bridge.cpp:213, composer/quickstart.cpp:312). The close record, the recovery scan
   and the plan text are then read on the branch where they were left. The window names a non-main branch in the status,
   with the way back to main (Edit > Switch branch...).

4. **After the independent reading (2026-12-23).** `startOnShownBranch()` (file-local in document.cpp) writes the start mark
   and then remembers the branch; `attachImpl` and `switchBranch` both call it. `branchClosedBefore()` names the branch of a
   song without a remembered one. A failed Export is kept in `recoveryExportFailure()` and said by
   `MainWindow::announceExportFailure()`.

## Technical Context

**Language/Version**: C++20; src/gui (Qt Widgets). No change in src/workspace (the service calls exist).
**Testing**: tests/gui/test_mg4350_recovery_every_door.cpp (mg_studio_tests, offscreen; written red first from today's
code, see research.md R1): the window with the question on, crashed songs made as test_studio_recovery.cpp does, the
question answered by a timer with Open read-only; song file bytes compared.
**Constraints**: MG-4349 (slot 8) edits the top of `attachWorkspace`, `openProject`, `load`, `askAboutUnsavedSong` and
one line in `build()`; this feature touches none of those lines. MG-4049's busy guard stays as it is. No build now (the
lead's full test run); build and tests after the lead's go.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| II Local-first, offline | no door contacts a provider; nothing sent | PASS |
| Qt-free core | no src/workspace change; core untouched | PASS |
| Studio 2.0 durable workspace | the question comes before anything is written; read-only writes nothing; locks and stale revisions refused as today | PASS |
| V Honest verification | red test first on today's code; one planted fault per acceptance part; doors that do not exist are named out of scope, never passing | PASS |

Post-design re-check: PASS (the design adds one signal, three private functions and one constructor call).

## Files

- src/gui/mainwindow.h/.cpp: `installRecoveryQuestion()` (the inline decider moved), `afterSongAttached()` (steps moved
  from `openSongWorkspace`), one `connect` in the constructor, the branch named in the status.
- src/gui/document.h/.cpp: signal `workspaceAttached()`, one emit at the end of `attachWorkspace`; file-local
  `shownBranch()`, `branchClosedBefore()` and `startOnShownBranch()`, called in `attachImpl` and `switchBranch`;
  `recoveryExportFailure()`.
- tests/gui/test_studio_recovery.cpp (Export into an existing file opens the song read-only).
- docs/guides/professional.md, docs/guides/troubleshooting.md.
- tests/gui/test_mg4350_recovery_every_door.cpp, tests/qt/CMakeLists.txt (one registration).

## Project Structure

```text
specs/4350-mg-4350-recovery-every-door/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  contracts/doors.md  checklists/  tasks.md
```

## Complexity Tracking

None.
