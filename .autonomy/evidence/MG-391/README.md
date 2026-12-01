# MG-391 History integration: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC 19.51 + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest in Release;
Debug not built. This is the integration gate of the persistent versions phase (MG-377..MG-390); it adds tests only.

| Log | What |
|---|---|
| first-build.log, first-run.log | First build and run of the core gate (passed on the merged phase code) |
| red-phase.log, red-phase-planted-loss.log | Sensitivity run: one version deleted behind the service's back; the gate fails at that step ("planted loss detected") |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: 160/160 passed (gate, planted loss, SQLite gate, every versions-phase suite, backup/restore/archive, all `workspace_*` and `test_workspace_*`, `ux.*`, `docs.*`, `governance.*`, `research.*`, architecture) |
| ctest-gate-verbose.log | Gate output with per-operation counts |
| ctest-gate-final.log | The three gate tests after the convergence addition (restart between staging and committing) |
| core-build.log, core-ctest.log | Qt-free core-only build in Release; core tests 55/55 passed |

Gate results (core, memory store, 200 seeds x 30 steps): 6000 invariant checks, 0 violations - every observed version
not explicitly removed loaded with its original content hash, exactly the 22 candidates removed by explicit cleanups
were gone, the graph check with content was clean after every step, and the locked note never changed; 726 stale
attempts (manual commit, approval of stored candidates, merge commit, restore with an outdated bridge) all refused with
the store unchanged; 336 lock-bypass attempts (manual edits of the locked note, assistant candidates touching it, merges
left with lock conflicts) all refused; 380 restarts reproduced heads, undo/redo states, names and history. Operation
counts: accept 152, branch 379, candidate 384, cleanup 20, diff 388, edit_alternative 215, edit_main 365, lock_bypass
260, merge 223, name 374, promote 115, redo 184, restart 380, restore 350, stage_promotion 127, stale 367, undo 187.

SQLite (`test_history_integration`): every operation with the database closed and reopened after each step (heads, undo
states, names and the history digest identical; graph check clean), a merge conflict resolved keeping current, undo/redo
and restore, a candidate touching the locked note refused, promotion and staged promotion, naming and cleanup; a restart
between staging and committing (valid while the head is unchanged, stale after a later change); a stale approval
prepared before a restart and a lock bypass after a restart refused with nothing written; archive export/import with an
equal history description and every version decoding with its content hash.

Limits: automated evidence only; random operations cover the phase's public operations, not every interleaving; no
human or listening study (not applicable by owner decision).
