# MG-348 Backup scheduling: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1. Light-check policy: Release build + ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_backup_schedule_standalone` built against the stub scheduler and failing |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release-full.log | Full Release ctest after the studio wiring and the merge of main: 683/683 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace|orchestration` core tests: 31/31 passed |

What the tests show. Core (SIMULATED clock, scripted snapshot store over a memory workspace): policy bounds refused
outside 1..168 h, 1..365 kept, 16 MiB..1 TiB; rotation removes scheduled backups beyond the keep count and over the
quota oldest first, never the newest scheduled one, never named, manual or unreadable ones, and keeps a backup that
lists a version found nowhere else (counted in keptUnique) - checked against an independent "no version lost" oracle;
over 10 simulated days with ticks every hour exactly one scheduled backup per open day (a missed day is caught up at the
next tick), the clock going backwards creates nothing, keep = 3 is held; a named backup and a manual backup survive nine
more days of rotation; a named backup without a name is refused; an injected snapshot failure stays in the status
(sticky across refreshes) until the next backup succeeds; with a 17 MiB unreadable folder against a 16 MiB quota the
status reports over-quota and the folder is not deleted; disabled scheduling creates nothing; a scheduled backup that cannot be removed because a file in it is held open (a real Windows sharing refusal) stays whole and listed, the status shows ws.backup.prune, and the next rotation after release removes it (removal hides the folder with one rename first, so no half-deleted backup is ever listed). Studio (real SQLite
workspace): the first scheduled backup is created when the song opens; File > Back Up Now writes a second verified
backup and the status label (object name backupStatusLabel, accessible name "Backup status: ...") updates without
paths; a named backup keeps its label; with a file in place of the backup folder the label shows the failure (reason
ws.backup.root) after opening and after Back Up Now, and the next successful backup clears it.

Also regenerated: docs/round3/ux/inventory.json/.md (three File menu actions and the status label); rows added to docs/round3/ux/capability-map.md and docs/round3/ux/keyboard.md (access keys U, C, T in the File menu). Note: the research notes of MG-349..MG-351 were committed early with the MG-348 work-in-progress commit (documentation only).

Limits: the multi-day behavior uses a simulated clock; no wall-clock multi-day run, no removable media. Backups run only
while the studio has the song open.
