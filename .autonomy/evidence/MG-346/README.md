# MG-346 Startup recovery: evidence

Source base: see source-revision.txt (the feature commit follows it; MG-345 commit merged with main as 8f4923fc).
Host: owner's Windows 11 development machine, MSVC + Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted
ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_recovery_standalone` built against the recovery stubs and failing |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest (recovery, shutdown, journal, checkpoint, autosave, SQLite, durability, crash, session SQLite/service, orchestration, in-flight/intent/receipt, document/MGL/session/workbench workspace, studio, composer session, keyboard map, accessible naming, focus traversal, `ux.*`, `docs.*`, `governance.*`, research, library): 103/103 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace|orchestration` core tests: 28/28 passed |

What the tests show. Core (memory store; simulated stop = the objects are abandoned without the MG-345 close sequence):
the previous session is dirty with plain reasons; the scan writes nothing (version, event and checkpoint counts equal);
it reports the stored head, the timer-checkpoint drafts, the pending proposal and the next task; Recover moves the
running task with a dispatch intent to uncertain and the other to interrupted, lists the lost request for an explicit
decision, keeps score, drafts and proposal, adds no version and calls the stand-in sender 0 times; a normal close
scans clean, a close that interrupted a task scans interrupted with that task next, versions stored after the close
scan dirty, a workspace without checkpoints scans clean with a note; a read-only opener can scan but not recover.
Studio (real files): after a dropped document the decider is asked once with "dirty"; Recover shows the same score,
drafts and pending proposal; Open read-only leaves the database file byte-identical; Export refuses an existing file
(left untouched) and writes a .mgproj equal to the stored version, then opens read-only; a normal close reopens without
asking.

Also regenerated: docs/round3/ux/inventory.json/.md (the recovery dialog and its Export file dialog; the MG-342 Retry
save action, which the previous main merge had taken from main's inventory).

Integration note for the lead: the request journal (MG-339..MG-341 after the integration) writes the `tasks.status`
projection itself, and the MG-359 session service refuses to load a session whose projection disagrees with its
transition history (orch.session.corrupt). A session that cannot be read is reported by the scan and left untouched
here; the MG-345 close reports it as not clean. The tests keep journal attempts on tasks of a finished session.

Limits: simulated stop only (no process kill or power cut in this feature's tests); no power-cut claim; the recovery
dialog itself (MainWindow default decider) is used only on the launch() path and is not driven by automation. User-
profile paths in logs are replaced by %USERPROFILE%.
