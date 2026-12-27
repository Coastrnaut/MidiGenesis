# Tasks: Songs in no index block the removal of a worktree (MG-4730)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/guard.md, quickstart.md

**Tests**: required, written first. Boxes are ticked by the implementer from the implementer's own logs.
Every test makes its own small git repository in a fresh temporary folder. No test and no run touches a real worktree.

## Phase 1: Setup

- [x] T001 Create cmake/song_folders.cmake with `MG_TEST_OUTPUT_FOLDERS` exactly as listed in contracts/guard.md and `MG_SONG_ENDINGS` (`mid midi mgl mgchart mgproj mgarchive`) (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look): song_folders.cmake:6, 12-14 hold the 6 endings and the 16 folders of the contract)

## Phase 2: Foundational

- [x] T002 Write repo_check.cleanup_unindexed_songs in tests/repo_check/song_backup/unindexed_songs.cmake (own repository, worktrees, backup, junction through (ticked 2026-12-26: met, outside reader's last look, judge-4730-final.md: "something unreadable" has its case; red in p34-fr006.log, green in p34-clean.log at b496f9c64e)
  tests/evidence/folder_link.cmake) with every row of contracts/guard.md, and register it in tests/repo_check/batches/song-backup-guard.cmake; see it red on "song not in Git, no
  index, absent" with today's code (SC-001)

## Phase 3: User Story 1 - A song in no index survives (P1)

**Independent Test**: T002.

- [x] T003 [US1] Add planted cases to the self-test in tools/repo_check/checks/song_backup_guard.cpp: endings, letter case, several files, empty file, broken-off copy, Git's list (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: all named cases are in the self-test; gate 8 #2922 governance.song_backup_guard_selftest "Passed"; red p30-cpp02-letter-case, p30-cpp05-foreign-cache, p30-mgarchive-out)
  (same, changed, CR LF, mixed line ends, not an ordinary file), test output folders, a cache of another folder (FR-001, FR-002, FR-003, FR-006)
- [x] T004 [US1] Collect song files by `symlink_status().type()`, refuse links that aren't symbolic and unreadable entries, and compare with Git's list and the backup in (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: red p30-cpp01, -cpp03, -cpp04, -cpp06, -cpp07, -cpp13 on repo_check.cleanup_unindexed_songs)
  tools/repo_check/checks/song_backup_guard.cpp (FR-001, FR-002, FR-003, FR-006, FR-012); indexed songs as before, an index that is in Git left out (FR-007)
- [x] T005 [US1] Find the reachable commit, make Git's list, hand it over with the test output folders, print the advice, and report `remove_incomplete` in (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: worktree_cleanup.cmake; red p30-cm01, -cm06, -cm07, -cm09)
  cmake/worktree_cleanup.cmake (FR-002, FR-012, FR-013); exit codes and "never force" stay (FR-007)

## Phase 4: User Story 2 - Closed folders stay closed (P1)

**Independent Test**: T006 and the closed rows of T002.

- [x] T006 [US2] Record every opened folder in the self-test of tools/repo_check/checks/song_backup_guard.cpp: several letter cases, a song inside, a song file with a closed name; change (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: opened folders recorded, several letter cases, exit 2; gate 8 #2922 "Passed"; its two faults are T017's)
  `holdout-not-entered` to exit 2 (FR-004, FR-007, SC-002)
- [x] T007 [US2] Write closed entries to `--closed-out`, refuse without it, in tools/repo_check/checks/song_backup_guard.cpp; ask Git about each entry in cmake/worktree_cleanup.cmake and (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: red p30-cm02, -cm03, -cm04, -cm05, -cpp08, -cpp09)
  leave the word out of Git's list (FR-004, FR-005)

## Phase 5: User Story 3 - Every way of removal uses the guard (P2)

**Independent Test**: T009, T012, T014.

- [x] T008 [US3] Add `CHECK_ONLY` with an optional `BACKUP` to cmake/worktree_cleanup.cmake, with its rows in T002 (FR-008) (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: cases no-backup and every finish; red p30-cm08)
- [x] T009 [US3] Write evidence.temporary_worktree_songs in tests/evidence/worktree_songs/worktree_songs.cmake and register it in tests/evidence/CMakeLists.txt: a `post-checkout` hook of (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: "Test #3799: evidence.temporary_worktree_songs ... Passed" in p30-clean.log; first red ws-red.log; red p30-cpp10, -cpp11, -cpp12, -py01)
  the made-up repository plants the song; the four places with and without the song, and with the program missing (FR-008, FR-009)
- [x] T010 [US3] Add `worktreeKept` in tools/evidence/worktree_check.cpp and tools/evidence/worktree_check.h; call it in tools/evidence/cleanroom.cpp and tools/evidence/equiv_run.cpp, move the (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look): worktree_check.*, cleanroom.cpp:303-313, equiv_run.cpp:27-45, takeSongs, both schemas, bundle.cpp:763, CMakeLists.txt:80; red p30-cpp10 to -cpp12 on evidence.temporary_worktree_songs)
  run's songs, add the new fields to tools/evidence/record-schemas.json, tools/evidence/bundle.cpp (`cleanroomMd`) and tools/evidence/CMakeLists.txt (FR-008, FR-009)
- [x] T011 [US3] Add `worktree_kept` to scripts/experiments/evidence.py and use it in `freeze_build` and in scripts/experiments/e26/analysis.py, without a second try after a refusal (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look): evidence.py:1695, 1778-1788; e26/analysis.py:56-66, 102; red p30-py01-not-asked on evidence.temporary_worktree_songs)
  (FR-008, FR-009)
- [x] T012 [P] [US3] Add cases for songs outside and inside the test output folders to tests/r6/agent_slot/slot_builds_test.cmake, see them red, then collect song files in `_builds_walk` of (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look, MG-4730 tasks one by one); plant logs of the integration check join-r2/g8b at c2fe184ad3, each red in its own test, p30-clean.log 6 of 6 green: first red slot-red.log; idle_builds.cmake:376-380, 553; red p30-cm10-idle-no-search on governance.r6_agent_slot_builds; "Test #2652: governance.r6_agent_slot_builds ... Passed" in p30-clean.log)
  cmake/idle_builds.cmake and keep the tree (FR-010)
- [x] T013 [US3] Give the made-up repository of `evidence.r7_cleanroom` the two scripts in tests/r6/r7/pipeline_harness.cpp, so that its worktree is still removed (FR-008) (ticked 2026-12-26 from the log that the outside reader's last look asks for: e1-cleanroom.log at b9e13379d6, "Test #3953: evidence.r7_cleanroom ... Passed")
- [x] T014 [P] [US3] Add the check worktree-removal-guarded in tools/repo_check/checks/worktree_removal_guarded.cpp with its self-test, registered as governance.worktree_removal_guarded and (ticked 2026-12-26 from the logs: gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log: "Test #2920: governance.worktree_removal_guarded ... Passed" and "Test #2921: governance.worktree_removal_guarded_selftest ... Passed"; red with the planted new removal, integration check p30-cm11-new-removal.log at c2fe184ad3: "Test #2920: governance.worktree_removal_guarded ...***Failed  Required regular expression not found. Regex=[worktree removal guarded: OK"; green again in p30-clean.log)
  governance.worktree_removal_guarded_selftest in tests/repo_check/batches/song-backup-guard.cmake (FR-011, SC-003)

## Phase 6: Polish

- [x] T015 Say in the heads of cmake/worktree_cleanup.cmake, cmake/idle_builds.cmake and cmake/agent_slot.cmake what is checked now (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look): all three heads say it; agent_slot.cmake:15 has a slip, "MG-1836: MG-4730: removes")
- [x] T016 Measure 100,000 files (SC-004) with a made-up folder; keep the log outside the repository (ticked 2026-12-26 from the log t016-100000-files.log: 100,000 files in 1,000 folders, three runs, exit 0, 0.26 to 0.32 s)
- [x] T017 Plant each fault of the table in spec.md; keep patch and CTest log in C:/GIT/MidiGenesis-tmp/w-4730/planted/ (ticked 2026-12-26: met, outside reader's last look, judge-4730-final.md: all 35 red for the reason each names; logs p30-*.log and p34-*.log copied to planted/logs/)
- [x] T018 Run the tests of quickstart.md through cmake/build_token.cmake with the test pool; keep the log (ticked 2026-12-26 from the logs that the outside reader's last look asks for: p34-clean.log at b496f9c64e, 18 of 18; e1-cleanroom.log at b9e13379d6, evidence.r7_cleanroom and governance.r6_agent_slot_builds "Passed")
- [x] T019 Renew the generated lists in a last commit of their own (ticked 2026-12-26: met, outside reader's second look (closeout-gate8-reader.md, Second look): 8fb5b826d4 is a lists commit after the last code change ea1be3bb24; the 4 new tests are in test-audit.tsv)

## Dependencies

T001 and T002 first. T004 before T005; Story 2 after T005 (same files). T008 before T009 to T011 and T013. T012 needs only T001; T014 comes after T010 to T012, because it counts their lines.

## Parallel examples

T012 beside T004.

## Implementation strategy

First delivery: stories 1 and 2 together; until then nobody relies on "OK 0 songs in 0 indexes".
