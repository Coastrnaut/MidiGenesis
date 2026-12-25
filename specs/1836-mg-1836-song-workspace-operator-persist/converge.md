# Outside converge: MG-1836

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome converged (0 gaps)

An operator feature: the entry point is the operator command
`cmake -DWORKTREE=<dir> -DBACKUP=<dir> -DCHECK=<mg_repo_check> -P cmake/worktree_cleanup.cmake` (named in
cmake/agent_slot.cmake:15) -> `mg_repo_check song-backup-guard --worktree --backup` (cmake/worktree_cleanup.cmake:34;
tools/repo_check/checks/song_backup_guard.cpp) -> on exit 1 "stopped", exit 2 "refused", nothing removed (:41-46) -> on
exit 0 `git worktree remove <dir>` from the main checkout, never --force (:50-56).
Guard: holdout paths refused before anything is opened (song_backup_guard.cpp:26, :108-111), overlap (:115), malformed
index (:119-146), every missing/different song listed (header :10-11). Backup read only.
Gate tests (join-r1-product.log): repo_check.cleanup_requires_song_backup (tests/repo_check/song_backup/song_backup.cmake,
real git worktree in a temporary repository; registered tests/repo_check/batches/song-backup-guard.cmake:4-9; tier_gate) and
governance.song_backup_guard_selftest (17 cases; tier_fast;tier_gate): both Passed.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 check every index under the worktree first | worktree_cleanup.cmake:34 -> guard | repo_check.cleanup_requires_song_backup; governance.song_backup_guard_selftest; Passed | n/a | no |
| FR-002 any absent/different song: remove nothing, name each | :41-46 | both tests (absent and differs cases, song_backup_guard.cpp:233-241); Passed | "MISSING <rel> absent" / "sha256 differs", "worktree_cleanup: stopped; <dir> was not removed" | yes (pass patterns and case checks) |
| FR-003 all confirmed: normal non-forced removal | :50-56 | repo_check.cleanup_requires_song_backup (worktree gone, 3 confirmed); Passed | summary line | yes |
| FR-004 malformed index / missing backup / overlap stop with a named reason | guard refusals (:115, :119-146) | governance.song_backup_guard_selftest; Passed | "REFUSED <reason>" | yes |
| FR-005 never enter/open holdout paths | :26, :108-111 and the walk | governance.song_backup_guard_selftest (holdout_path cases); Passed | "REFUSED holdout_path" | yes |
| FR-006 backup only read | guard reads only | repo_check.cleanup_requires_song_backup (backup hashed before/after); Passed | n/a | no |
| SC-001 1 of 3 absent: worktree byte-identical | as FR-002 | repo_check.cleanup_requires_song_backup; Passed | as FR-002 | no |
| SC-002 1 changed: same, "sha256 differs" | as FR-002 | both; Passed | "sha256 differs" | yes |
| SC-003 3 of 3: worktree gone, 3 confirmed | as FR-003 | repo_check.cleanup_requires_song_backup; Passed | "3 confirmed" | yes |
| SC-004 backup byte-identical in every case | as FR-006 | repo_check.cleanup_requires_song_backup; Passed | n/a | no |

Note (lost work, low; outside this spec's FRs): the guard runs only when the operator uses cmake/worktree_cleanup.cmake.
A plain `git worktree remove` and cmake/agent_slot.cmake ACTION=release (:265) do not call it; the spec (spec.md:17)
names those as today's ways and adds the guarded command beside them.
