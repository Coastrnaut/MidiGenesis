# Outside converge: MG-1836
Date: 2026-12-24. Commit: 8d6b3e0d23 (gate 3's commit). Batch: conv-r batch-01 (outside reader, owner decision 450; decision 446, dialogue A, A1-A3).
Readers: outside reader of conv-r batch-01 (verdicts-01.tsv, outcome-01.tsv); box judge D (judge-D-verdicts.tsv).
Outcome: converged
Skill result: converged
This replaces the outside converge.md of commit 97926bd18a, which read its results from join-r1-product.log; that version stays in Git history.

Gate: gate 3, run 20261224T145510Z (.autonomy/evidence/MG-1807/20261224T145510Z/test-product.log). Test lines confirmed Passed there:
repo_check.cleanup_requires_song_backup #2832, governance.song_backup_guard_selftest #2833.

| Req | Entry point and caller chain (file:line) | Gate test (labels) | Verdict | Evidence | Gap |
|-----|-----|-----|-----|-----|-----|
| FR-001 | operator: cmake -P cmake/worktree_cleanup.cmake (named in cmake/agent_slot.cmake:15) -> mg_repo_check song-backup-guard (tools/repo_check/checks/song_backup_guard.cpp) | repo_check.cleanup_requires_song_backup [tier_gate] Passed (#2832); governance.song_backup_guard_selftest [tier_fast;tier_gate] Passed (#2833) | met | every songs/index.csv under the worktree checked at the same relative path in the backup (song_backup_guard.cpp:119-150). | — |
| FR-002 | operator: cmake -P cmake/worktree_cleanup.cmake (named in cmake/agent_slot.cmake:15) -> mg_repo_check song-backup-guard (tools/repo_check/checks/song_backup_guard.cpp) | repo_check.cleanup_requires_song_backup [tier_gate] Passed (#2832); governance.song_backup_guard_selftest [tier_fast;tier_gate] Passed (#2833) | met | MISSING <rel> absent / sha256 differs for every file, exit 1, script removes nothing (worktree_cleanup.cmake:40-43). | — |
| FR-003 | operator: cmake -P cmake/worktree_cleanup.cmake (named in cmake/agent_slot.cmake:15) -> mg_repo_check song-backup-guard (tools/repo_check/checks/song_backup_guard.cpp) | repo_check.cleanup_requires_song_backup [tier_gate] Passed (#2832); governance.song_backup_guard_selftest [tier_fast;tier_gate] Passed (#2833) | met | normal git worktree remove, never --force (worktree_cleanup.cmake:8,56). | — |
| FR-004 | operator: cmake -P cmake/worktree_cleanup.cmake (named in cmake/agent_slot.cmake:15) -> mg_repo_check song-backup-guard (tools/repo_check/checks/song_backup_guard.cpp) | repo_check.cleanup_requires_song_backup [tier_gate] Passed (#2832); governance.song_backup_guard_selftest [tier_fast;tier_gate] Passed (#2833) | met | malformed_index, missing_backup, overlap refused exit 2; git refusal -> remove_refused (guard :108-151; script :53-60). | — |
| FR-005 | operator: cmake -P cmake/worktree_cleanup.cmake (named in cmake/agent_slot.cmake:15) -> mg_repo_check song-backup-guard (tools/repo_check/checks/song_backup_guard.cpp) | repo_check.cleanup_requires_song_backup [tier_gate] Passed (#2832); governance.song_backup_guard_selftest [tier_fast;tier_gate] Passed (#2833) | met | [closed folder word] in arguments refused; [closed folder word] folders and rows never entered (guard :26,52,108-132). | — |
| FR-006 | operator: cmake -P cmake/worktree_cleanup.cmake (named in cmake/agent_slot.cmake:15) -> mg_repo_check song-backup-guard (tools/repo_check/checks/song_backup_guard.cpp) | repo_check.cleanup_requires_song_backup [tier_gate] Passed (#2832); governance.song_backup_guard_selftest [tier_fast;tier_gate] Passed (#2833) | met | backup only read (no write calls in the guard). | — |
| SC-001..SC-004 | operator: cmake -P cmake/worktree_cleanup.cmake (named in cmake/agent_slot.cmake:15) -> mg_repo_check song-backup-guard (tools/repo_check/checks/song_backup_guard.cpp) | repo_check.cleanup_requires_song_backup [tier_gate] Passed (#2832); governance.song_backup_guard_selftest [tier_fast;tier_gate] Passed (#2833) | met | cases in tests/repo_check/song_backup/song_backup.cmake (per tasks T008 and the passing test). | — |

## Open boxes
None: 26 checklist items and 8 tasks ticked, 0 open (judge D).

## Gaps
None.
