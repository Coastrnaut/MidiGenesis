# MG-829 (R6-253) evidence: locks by track identity, not track name

Closes RP-178 F2-02. Slot: .claude/worktrees/slot-7, branch feat/mg-829-locks-by-track-id.
Revision tested: 8ad654cb9229c079a52b0361f1c4102a04d360b7 (main 60a9f547 merged). Offline, 0 USD, no provider call.
Platform: Windows x64, MSVC, preset windows-msvc / windows-msvc-release, Git Bash, below-normal priority, -j 8.

| Step | Command | Exit | Log | sha256 |
|---|---|---|---|---|
| test-first (stubs, revision 12667b8f + build fix) | `ctest --preset windows-msvc-release -R "^core\.r6_lock_" --output-on-failure -j 3` | non-zero (3/3 failed as required; exit code not captured, log shows "0% tests passed, 3 tests failed") | test-first-fail.log | 5b621256e4a75476302622783e7504affe79b316d3deacb60e371f12107518e2 |
| configure after merge | `cmake --preset windows-msvc` | 0 | (scratch) | - |
| build | `cmake --build --preset windows-msvc-release -j 8` (belownormal) | 0 | (scratch, 0 errors) | - |
| count check | `ctest --preset windows-msvc-release -N -R "^(core\.r6_lock_by_track_id\|core\.r6_lock_duplicate_names\|core\.r6_lock_id_migration)"` | 0 (Total Tests: 3) | count-check.log | 886a3dd96a31c141695e89ce2dc25def521bc1441000624f9251aca70d609749 |
| named tests | `R6RX='^^(core\.r6_lock_by_track_id^\|core\.r6_lock_duplicate_names^\|core\.r6_lock_id_migration)' ctest --preset windows-msvc-release -R %R6RX% -j 8 -V` | 0 (3/3) | named-tests.log | cdebbf47999b790ab1efced23d1a6209512791bd88c4c47036c01ea4662ab831 |
| full Release suite | `ctest --preset windows-msvc-release -j 8` (belownormal) | 0 (1292/1292, 0 timeouts) | full-release-ctest.log | 1cb29316879621e2ecf4bd9b5eece2825e7950fa76df437163d829a80e499819 |
| core-release build and tests | skipped (B6, the gate covers) | - | - | - |

Acceptance mapping: US1 -> core.r6_lock_by_track_id; US2 (F2-02 repro: edit of the unlocked Piano, tempo-only change,
refusal "track:Piano#2 (track 2 of 2)", unlock of one of two, canon LEAD/LEAD, SMF import ids, ambiguous LockEdit) ->
core.r6_lock_duplicate_names; US3 (ids in stored order on import, stored workspace unchanged with the same locks,
stored-order identification without ids) -> core.r6_lock_id_migration. Existing lock tests: part of the full suite.

Final-merge note: an intermediate full run after merging main d0a52fb6 had 1289/1292 (core.r6_tension_realised failed
on main itself, fixed on main by fecadfad; ux.usability_baseline and governance.r6_premerge_freshness were load-related
and passed alone). After merging main 60a9f547 the final full run above is 1292/1292.
