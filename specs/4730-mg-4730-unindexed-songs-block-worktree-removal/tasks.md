# Tasks: Songs in no index block the removal of a worktree (MG-4730)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/guard.md, quickstart.md

**Tests**: required, written first. Boxes are ticked by the implementer from the implementer's own logs.

## Phase 1: Setup

- [ ] T001 Write a helper in tests/repo_check/song_backup/ that makes a git repository, a worktree with an ignored folder, and a backup in a temporary folder

## Phase 2: Foundational

- [ ] T002 Write repo_check.cleanup_unindexed_songs in tests/repo_check/song_backup/ and register it in tests/repo_check/batches/song-backup-guard.cmake with the rows of
  contracts/guard.md; see it red on "untracked song, no index, absent" (SC-001)

## Phase 3: User Story 1 - A song in no index survives (P1)

**Independent Test**: T002.

- [ ] T003 [P] [US1] Add planted cases to the self-test in tools/repo_check/checks/song_backup_guard.cpp: endings, letter case, several files, empty file, unreadable folder
  (FR-001, FR-003, FR-006); see them red
- [ ] T004 [US1] Collect and compare song files in tools/repo_check/checks/song_backup_guard.cpp (FR-001, FR-002, FR-003, FR-006, FR-011)
- [ ] T005 [US1] Hand over the tracked list and print the advice in cmake/worktree_cleanup.cmake (FR-002, FR-012); exit codes and "never force" stay (FR-007)

## Phase 4: User Story 2 - Closed folders stay closed (P1)

**Independent Test**: T006.

- [ ] T006 [P] [US2] Test with a record of every opened folder, several letter cases and a song inside, in the self-test of
  tools/repo_check/checks/song_backup_guard.cpp (FR-004, SC-002); see the refusal case red
- [ ] T007 [US2] Refuse for an untracked closed folder in tools/repo_check/checks/song_backup_guard.cpp and cmake/worktree_cleanup.cmake; exclude the word from the git call
  (FR-004, FR-005)

## Phase 5: User Story 3 - Every way of removal uses the guard (P2)

**Independent Test**: T008 to T010.

- [ ] T008 [US3] Test and add the call in tools/evidence/cleanroom.cpp, tools/evidence/equiv_run.cpp, scripts/experiments/evidence.py and
  scripts/experiments/e26/analysis.py (FR-008)
- [ ] T009 [P] [US3] Test and add the search in cmake/idle_builds.cmake (FR-009)
- [ ] T010 [US3] Add the check governance.worktree_removal_guarded in tools/repo_check/checks/ (FR-010, SC-003)

## Phase 6: Polish

- [ ] T011 Measure 100,000 files (SC-004) with the helper of tests/repo_check/song_backup/; keep the log outside the repository
- [ ] T012 Plant each fault of the table in spec.md; keep patch and CTest log in C:/GIT/MidiGenesis-tmp/spec-uncertain/planted/
- [ ] T013 Run the tests of quickstart.md through cmake/build_token.cmake with the test pool; keep the log

## Dependencies

T001 and T002 first. Story 2 after T004 (same file). Story 3 after T007.

## Parallel examples

T003 beside T002; T009 beside T008.

## Implementation strategy

First delivery: stories 1 and 2 together; until then nobody relies on "OK 0 songs in 0 indexes".
