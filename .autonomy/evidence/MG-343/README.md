# MG-343 Periodic checkpoint: evidence

Source base: see source-revision.txt (the feature commit follows it; MG-342 commit c3e272c on main 9348e79 merged with the
MG-337..MG-341 branch). Host: owner's Windows 11 development machine, MSVC + Qt 6.11.1 (QSQLITE). Light-check policy:
Release build + targeted ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_checkpoint_standalone` built against scheduler stubs and failing |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: checkpoint, studio checkpoint, autosave, studio autosave, plan bridge, session record, document/MGL/session/workbench workspace, durability, studio, MGL editor, composer session/workbench, keyboard map, accessible naming, focus traversal, `ux.*`, `docs.*`, `governance.*`, research: 89/89 passed |
| ctest-converge.log | `test_studio_checkpoint` after convergence task T017 (session.view in the close checkpoint): 1/1 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace` core tests: 19/19 passed |

What the tests show: simulated milliseconds - clean: 0 checkpoints in 120 s; dirty: written at exactly 10 s; 60 s of
typing: 6 checkpoints; stage/close/manual written at once; injected failure: sticky error, draft still dirty, paid work
paused, cleared by the next interval's success (badge back to clean); read-only refused without pausing; reserved
AI-outcome keys refused; autosave edit stored at 500 ms while 60 s of ticks add no version; a checkpoint success with a
pending manual edit leaves the badge "Unsaved changes". Real SQLite workspace (2 s interval, real time): stage
checkpoint at attach; nothing written while clean; MGL editor text kept without Save draft and restored on reopen;
composer persist = stage, Save draft = manual; close writes the close checkpoint with the studio view.

Limits: process-level only; no power-cut claim; the studio wakes the scheduler once a second. User-profile paths in
logs are replaced by %USERPROFILE%.
