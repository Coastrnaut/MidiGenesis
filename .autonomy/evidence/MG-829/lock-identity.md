# MG-829 (R6-253) evidence: locks by track identity, not track name

Closes RP-178 F2-02. Slot: .claude/worktrees/slot-7, branch feat/mg-829-locks-by-track-id.
Revision tested: 1e9d6bb2cb93ddb919716089c9df082208898d6f (main 5cdf1d97 merged). Offline, 0 USD, no provider call.
Platform: Windows x64, MSVC, preset windows-msvc / windows-msvc-release, Git Bash, below-normal priority, -j 8.

| Step | Command | Exit | Log | sha256 |
|---|---|---|---|---|
| test-first (stubs, revision 12667b8f + build fix) | `ctest --preset windows-msvc-release -R "^core\.r6_lock_" --output-on-failure -j 3` | non-zero (3/3 failed as required; exit code not captured, log shows "0% tests passed, 3 tests failed") | test-first-fail.log | 5b621256e4a75476302622783e7504affe79b316d3deacb60e371f12107518e2 |
| configure after merge | `cmake --preset windows-msvc` | 0 | (scratch) | - |
| build | `cmake --build --preset windows-msvc-release -j 8` (belownormal) | 0 | (scratch, 0 errors) | - |
| count check | `ctest --preset windows-msvc-release -N -R "^(core\.r6_lock_by_track_id\|core\.r6_lock_duplicate_names\|core\.r6_lock_id_migration)"` | 0 (Total Tests: 3) | count-check.log | abccb28f947eb85f3d53ab8f8652a726d387543a297d1406c50cf25a71b24f30 |
| named tests | `R6RX='^^(core\.r6_lock_by_track_id^\|core\.r6_lock_duplicate_names^\|core\.r6_lock_id_migration)' ctest --preset windows-msvc-release -R %R6RX% -j 8 -V` | 0 (3/3) | named-tests.log | 299ac14743e23875002ee7987ce7a1b0d1467fda6eacf09656a7da9df2ec755c |
| full Release suite | `ctest --preset windows-msvc-release -j 8` (belownormal) | 0 (1289/1289, 0 timeouts) | full-release-ctest.log | f2d94be94b8c3032d617cb76ce296c6a7333d64a22d977b5de08012e1c13370f |
| core-release build and tests | skipped (B6, the gate covers) | - | - | - |

Acceptance mapping: US1 -> core.r6_lock_by_track_id; US2 (F2-02 repro: edit of the unlocked Piano, tempo-only change,
refusal "track:Piano#2 (track 2 of 2)", unlock of one of two, canon LEAD/LEAD, SMF import ids, ambiguous LockEdit) ->
core.r6_lock_duplicate_names; US3 (ids in stored order on import, stored workspace unchanged with the same locks,
stored-order identification without ids) -> core.r6_lock_id_migration. Existing lock tests: part of the full suite.
