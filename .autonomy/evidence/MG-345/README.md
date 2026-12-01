# MG-345 Graceful shutdown: evidence

Source base: see source-revision.txt (the feature commit follows it; MG-344 commit 56bf0f8 merged with main 255892aa as
c6d39044). Host: owner's Windows 11 development machine, MSVC + Qt 6.11.1 (QSQLITE). Light-check policy: Release build +
targeted ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_shutdown_standalone` built against the shutdown stub and failing |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest (shutdown, journal, checkpoint, autosave, SQLite, durability, crash, session SQLite/service, orchestration, document/MGL/session/workbench workspace, studio, composer session, keyboard map, accessible naming, focus traversal, `ux.*`, `docs.*`, `governance.*`, research, library): 96/98 passed; the 2 failures are `ux.capability_map` and its negative test reporting `velocityLane` and `expressionLane` (MG-423/MG-424 controls merged from main without capability rows at that main revision; main 8c3becc1 has the rows, so the next merge of main resolves it; not caused by MG-345) |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace|orchestration` core tests: 27/27 passed |

What the tests show. Core (memory store): the dispatch hook ran before any write; pending edit and draft stored, close
checkpoint at the stored head; nothing pending still records the close; closing during generation moved the running
task to interrupted and the running task with a recorded dispatch intent to uncertain, left queued tasks and a saved
candidate unchanged, interrupted the session, sent nothing, and a second close moved nothing; injected failures at the
edit store and at the close checkpoint gave "not clean", no close record, no deleted record and the edit still
pending; a locked-note edit was reported while the close stayed clean; a read-only store wrote nothing. Studio (real
files): close with a pending edit and an MGL draft then reopen shows the same version, the close checkpoint is at the
head with the draft; a read-only second window's close writes nothing; a legacy window that never wrote the shared
recovery journal left another window's journal byte-identical and the owner could still clear it; with a simulated I/O
error the close decider's "cancel" kept the window open and "close anyway" left no close record and no deleted version.

Limits: process-level only; no power-cut claim; the Windows logoff path (commitDataRequest) is wired but not exercised
by automation; closing does not wait for an in-flight provider response (classified on reopen by MG-341). User-profile
paths in logs are replaced by %USERPROFILE%.
