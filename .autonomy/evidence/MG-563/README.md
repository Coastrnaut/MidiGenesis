# MG-563 Disk full and access failure: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1, other worktree builds running concurrently (load not controlled). Light-check policy: Release build +
targeted ctest, Qt-free core Release build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log, red-phase-test_fault_disk_access-output.txt | Both new tests built against the stub hook and the unchanged autosave and failing: the core check (hook did nothing) and the real-file matrix (`m48`: an error reported after COMMIT ran left the change stored, the retry was refused as stale and the failure stayed sticky); a test-side defect in the folder-ACL case (journal files left by the read-only oracle) was also visible and fixed in the test |
| build-release-targets.log, build-release.log | Release builds (/W4 /WX clean) |
| test_fault_disk_access-output.txt | QtTest output after the fix (every slot prints its MG-563 summary line) |
| ctest-release.log | Targeted Release ctest (fault_, autosave, checkpoint, disk_fault, workspace recovery/backup/archive/restore, studio disk fault, governance and docs): 73/73 passed |
| core-build.log, core-ctest.log | Qt-free core-only Release build (exit 0, no warnings) and core tests (same regex): 10/10 passed |
| analyze.md | /speckit-analyze report |

Defect found and fixed: an error reported after the commit step of an autosave (an uncertain outcome) left the change
stored while the save badge said failed; the next retry was refused as stale, the pending copy discarded and the failure
stayed sticky forever (paid work paused, "saved" never reachable). Never a false "saved", but not recoverable. Now the
retry re-reads the head and, when the stored music equals the pending music exactly, confirms the save (badge saved,
naming the stored head, `FlushResult::confirmed`, no second version). Different music keeps the MG-342 stale rule.

Faults and how they were produced (real vs simulated):

| Family | Injection | Kind |
|---|---|---|
| Injection matrix | the adapter's test statement hook reports ws.store.disk_full / io / permission / busy before or after every one of the 24 statements of one autosave transaction (192 points) | SIMULATED |
| Quota / disk full | the engine's page limit 4 pages above the file size; the engine itself refused with "database or disk is full" | REAL engine error (no disk filled, no NTFS quota) |
| Locked | a separate process (`fault_lock_holder`) held BEGIN IMMEDIATE | REAL |
| Permission | read-only attribute; explicit deny-write ACE for the current user on the file; deny create-file ACE on the folder (journal cannot be created); all in a temp folder and undone | REAL |
| Checkpoint faults | statement hook at COMMIT during periodic draft checkpoints | SIMULATED |

Invariants checked after every injection by an independent read-only connection: a "saved" badge names the file's
current version and the file holds the shown music (0 violations in 384 checks of the matrix and every other slot); a
failed badge offers retry with a classified, path-free message and action, and paid work is paused. Recovery: for every
kind a recovery copy of the shown music in another folder loads back equal, and a portable archive of the last saved
version exports and verifies while the failure is still shown (also while another process holds the lock).

No network code is involved. Limits: no physically full or failing drive, no real quota, no network share; the matrix
codes are simulated; the studio window is not exercised (it shows the same Qt-free save badge).
