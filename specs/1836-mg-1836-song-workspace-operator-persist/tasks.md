# Tasks: Cleanup requires song backup (MG-1836)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cleanup.md
**Feature test regex**: `^repo_check\.cleanup_requires_song_backup$|^governance\.song_backup_guard_selftest$`.
Reruns: `^build\.song_index$|^governance\.repo_structure`.
**Planted faults** (each must fail the test): (a) the ledger's fault: the script removes the worktree although the guard
exits 1; (b) the guard checks presence only, not SHA-256 → the changed-song case passes; (c) the guard stops at the
first missing song → the several-problems case names one; (d) the script uses `--force`; (e) the guard enters a
`holdout` folder (a planted unreadable index there must not be reported).
**Split**: none (about 2-3 h). **Song kinds**: experiment songs listed in a song index.
**Ruling needed**: the lead's CLAUDE.md cleanup wording to use `cmake/worktree_cleanup.cmake` (engineering section).

## Phase 1: Setup

- [X] T001 (the code written from it builds, g7-build7.log) Re-read `tools/repo_check/checks/temp_cleanup.cpp` (MG_REPO_CHECK registration and self-test), the MG-3456
  index format in `cmake/song_index.cmake:1-12` and `tests/repo_check/batches/c11.cmake` (`mg_add_repo_check`); no changes.

## Phase 2: Foundational

- [X] T002 (built, g7-build7.log; governance.song_backup_guard_selftest passed after its temporary root lost the closed word, 3a00383219; g7-final-2.log) Create `tools/repo_check/checks/song_backup_guard.cpp`: options `--worktree`, `--backup`, `--self-test`;
  refusals (exit 2: `bad_args`, `holdout_path`, `missing_backup`, `overlap`, `malformed_index <rel>`); walk deciding on
  each folder's path before entering it (skip "holdout" in any case and `.git`); add `song-backup-guard` to
  `tests/governance/repo_structure/repo_check_subcommands.txt`.

## Phase 3: User Story 1 - stop when a song is not backed up (P1)

- [X] T003 [US1] (governance.song_backup_guard_selftest passed, 17 cases, g7-final-2.log) In `song_backup_guard.cpp`: read each `songs/index.csv` (header `path,sha256,bytes`), check
  `<backup>/<entry rel>/<path>` size then SHA-256 (a row path that contains "holdout" in any case or `..` is a
  `malformed_index`, never opened); print `MISSING <rel> absent` or `MISSING <rel> sha256 differs` for
  every problem, exit 1; self-test cases for absent, differing, several, malformed and holdout.
- [X] T004 [US1] (repo_check.cleanup_requires_song_backup passed, g7-final-2.log) Create `cmake/worktree_cleanup.cmake` (`-DWORKTREE`, `-DBACKUP`, `-DCHECK`): run the guard; on a
  non-zero exit print its lines and fail with that exit, removing nothing; never pass `--force`.

## Phase 4: User Story 2 - proceed when all are backed up (P1)

- [X] T005 [US2] (repo_check.cleanup_requires_song_backup passed, g7-final-2.log) In `cmake/worktree_cleanup.cmake`: on guard exit 0 run `git worktree remove <WORKTREE>` from the main
  checkout; a refusal by git is reported as `REFUSED remove_refused` exit 2; print the guard's OK line.
- [X] T006 [US2] (repo_check.cleanup_requires_song_backup passed, g7-final-2.log) Create `tests/repo_check/song_backup/song_backup.cmake`: in a temporary folder (removed at the end) a
  git repository (commits with `-c user.name=test -c user.email=test@invalid`, no global config read) with a worktree holding `out/experiments/E01/songs/index.csv` and 3 synthetic `.mid` files; cases: 1
  absent (exit 1, named, worktree byte-identical), 1 changed (sha256 differs), 2 problems (both named), all backed up
  (removed, "3 songs"), no index (removed, "0 songs"), uncommitted change (exit 2 `remove_refused`, worktree kept);
  the backup's file hashes identical before and after every case; prints `cleanup_requires_song_backup: OK`.
- [X] T007 (registered in tests/repo_check/batches/song-backup-guard.cmake; both tests ran, g7-final-2.log) Register in `tests/repo_check/CMakeLists.txt`: `add_test(NAME repo_check.cleanup_requires_song_backup COMMAND
  ${CMAKE_COMMAND} -DCHECK=$<TARGET_FILE:mg_repo_check> -DROOT=${PROJECT_SOURCE_DIR} -DWORK=... -P
  .../song_backup/song_backup.cmake)` with PASS_REGULAR_EXPRESSION "cleanup_requires_song_backup: OK", RUN_SERIAL TRUE,
  TIMEOUT 300; `mg_add_repo_check(NAME governance.song_backup_guard_selftest CHECK song-backup-guard ARGS --self-test
  PASS_REGULAR_EXPRESSION "song-backup-guard self-test: OK")`.

## Phase 5: Polish

- [X] T008 (built, g7-build7.log; both feature tests passed, g7-final-2.log; build.song_index and governance.r8_repo_check_subcommands passed, g7-regress.log; plants (a)-(e) each turned a test red, g7-plants.tsv; usage line at cmake/agent_slot.cmake:15; honesty entry song_backup.cmake present, the self-test is covered by its repo-check program; temp_cleanup and cmake_script_policy checks passed, g7-1836-gov.log) Build `mg_repo_check`; run the feature regex and the reruns; apply planted faults (a)-(e) one at a time in a
  scratch copy and confirm each fails; add the usage line to the `cmake/agent_slot.cmake` header comment ("agent-*
  worktrees: remove with cmake/worktree_cleanup.cmake") add both tests to `tests/r6/end_user_paths/honesty-reasons.json`;
  run `^governance\.(temp_cleanup|cmake_script_policy|r6_test_honesty)$`.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008.

## Implementation strategy

Guard first (read-only, self-tested), then the script, then the end-to-end test.
