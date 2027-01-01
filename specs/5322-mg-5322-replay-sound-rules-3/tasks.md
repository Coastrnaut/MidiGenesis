---
description: "Task list for MG-5322: a song made with sound rules 3 replays under rules 3"
---

# Tasks: A song made with sound rules 3 replays under rules 3

**Input**: `specs/5322-mg-5322-replay-sound-rules-3/` (spec.md, plan.md, research.md, data-model.md, contracts/sound-rules-mark.md, quickstart.md)

**Tests**: required and first. The commit with the tests stands before the commit with the repair, so the red can be seen at the
test commit.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: Setup

None: both test programs exist.

## Phase 2: Foundational

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_sound_rules_replayed no. 4581, ac01_check_archive no. 425 Passed) In `tests/cli/studio/reports/song_replay_check.cpp`, let the helper that makes a planned song take the plan text and the rule number, without changing the songs of the existing modes

## Phase 3: User Story 1 - a song made with rules 3 is said to be the same (P1)

**Goal**: FR-001, FR-002. **Independent test**: `backlog.mg_5322.ac01_sound_rules_replayed`, `backlog.mg_5322.ac01_check_archive`

- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_sound_rules_replayed no. 4581 Passed) Test first: mode `sound_rules` in `tests/cli/studio/reports/song_replay_check.cpp`, registered in `tests/cli/studio/reports/reports.cmake`. The plan has `ENERGY 0.6; TENSION 0.9`. The song carries the mark "3" and rules 2 gives another file. One history holds a version of rules 1, 2 and 3, and all three are `reproduced`, with an empty `first_difference` (SC-001). The table of marks is checked, and `studio reproduce` gives the same file for the rules-3 version (FR-001, FR-005)
- [x] T003 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_check_archive no. 425 Passed) Test first: mode `sound_rules` in `tests/core/r6_archive/archive_check_check.cpp`, registered in `tests/core/CMakeLists.txt`. The archive of a song with an unchanged rules-3 version counts it as `reproduced` (SC-003)

## Phase 4: User Story 2 - a real change is still named (P1)

**Goal**: FR-003. **Independent test**: the same two tests

- [x] T004 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_sound_rules_replayed no. 4581 Passed) Test first: in the mode of T002, three rules-3 versions, one note of the second a semitone higher while its plan is kept. Exactly one `differs`, and `first_difference` names the second version, its part and both events (SC-002)
- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_check_archive no. 425 Passed) Test first: in the mode of T003, a second song whose first rules-3 version is unchanged and whose second has one note stored with other loudness. One `reproduced`, one `differs`, and `first_difference` names the second (SC-003)

## Phase 5: User Story 3 - rules 1 and 2 are untouched (P1)

**Goal**: FR-004. **Independent test**: the test of T002, and the unchanged modes `replay`, `difference` and `versions`

- [x] T006 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_sound_rules_replayed no. 4581 Passed) Test first: in the mode of T002, an arpeggio in A minor without HARMONY, stored once with rules 1 (no mark) and once with rules 2 (mark "2"). The two files differ, and both versions are `reproduced`

## Phase 6: The repair

- [x] T007 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_sound_rules_replayed no. 4581, ac01_check_archive no. 425 Passed) Add `soundRulesOfSong` to `include/midigenesis/mgl/replay.h` and `src/mgl/replay.cpp` (none gives 1, "3" gives 3, any other text gives 2) and use it in `storedCompile` (FR-001)
- [x] T008 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5322.ac01_sound_rules_replayed no. 4581 Passed) Use the same function in `src/cli/studio/studio_reproduce.cpp`; its behaviour does not change (FR-005)

## Phase 7: Polish

- [x] T009 (a reading; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, resting on reads-g17-replay-velocity.md) Read the diff: no golden song, fixture, stored hash or report field changes, and no user-visible text changes (FR-006)
- [x] T010 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 4603 and 427 Passed) Build and run the tests of quickstart.md: the two new tests are red on the test commit e2a8cf23ed and green at the tip (SC-004). Whoever builds the branch does this (decision 494: judged by the reader's report reads-494-b.md; no red run seen)

## Dependencies

T001 → T002 → T004, T006. T003 → T005. All tests before T007. T008 after T007. T010 last. T002 and T003 touch different files.

## Implementation strategy

One repair serves all three stories, so they are delivered together: first the tests, then T007 and T008.
