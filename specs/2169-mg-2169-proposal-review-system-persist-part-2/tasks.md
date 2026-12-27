# Tasks: Accept a proposal made on an older version, when asked

**Input**: design documents in `specs/2169-mg-2169-proposal-review-system-persist-part-2/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0534.ac02_stale_candidate_check` in tests/workspace/CMakeLists.txt and
  `backlog.cap_0534.ac02_stale_proposal_merged_when_asked` in tests/cli/studio/roles/roles.cmake, with rows in
  tests/test-audit.tsv

## Phase 2: Foundational

- [X] T002 Add `checkStaleCandidate` to include/midigenesis/workspace/stale_edit.h and src/workspace/stale_edit.cpp; share the clash
  comparison with `prepareReapplication` (FR-003, FR-004, FR-007)

## Phase 3: User Story 1 - Accept an older proposal when asked (P1)

**Goal**: both changes in one new version. **Independent test**: mode `merge_stale`, first part.

- [X] T003 [US1] Add the flag `--merge-stale` to src/cli/studio/studio_core.cpp and src/cli/studio/studio_proposals.cpp: earlier version
  of main allowed, check before the promotion, `stale_check` in the answer, history text (FR-001, FR-002, FR-005, FR-008)
- [X] T004 [US1] Write the accepting cases in tests/cli/studio/roles/roles_check.cpp (SC-001, SC-003)

## Phase 4: User Story 2 - Overlaps stay refused (P1)

**Goal**: no newer work lost. **Independent test**: mode `merge_stale`, second part, and the core check.

- [X] T005 [US2] Map the two codes to exit code 7 in src/cli/studio/studio_core.cpp and record the refusals (FR-006)
- [X] T006 [US2] Write the refusing cases in tests/cli/studio/roles/roles_check.cpp and the core cases in
  tests/workspace/stale_edit/stale_candidate_check.cpp (SC-002)

## Phase 5: Polish

- [X] T007 Update the comments on recorded codes in src/cli/studio/studio_proposal_records.h and the generated reference
  tests/resources/generated/reference/cli/command-catalog.md
- [X] T008 Compile the touched targets, warnings as errors
- [X] T009 Run the new tests (run deferred to the final test run) (met: backlog.cap_0534.ac02_stale_candidate_check and backlog.cap_0534.ac02_stale_proposal_merged_when_asked passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

Phase 2 before 3 and 4.

## Implementation Strategy

One commit; User Story 1 alone would be unsafe, so both stories ship together.

## Phase 6: Convergence

- [X] T010 Add newer edits of the meter and the tempo to tests/workspace/stale_edit/stale_candidate_check.cpp per FR-003 (partial)

## Phase 7: Convergence, 2026-12-13 (a named test for each half of every MUST)

- [X] T011 Plant a clash that only the newer song has, in tests/workspace/stale_edit/stale_candidate_check.cpp: it does not count per FR-004 (partial)
- [X] T012 Give a version that exists but is not one of the main song (the proposal's own) as `--base`, and a proposal whose merge makes a new clash between
  parts, in tests/cli/studio/roles/roles_check.cpp: refused, recorded, nothing changed per FR-002, FR-004 and FR-006 (partial)
- [X] T013 Name the track and the bar of the notes that are in conflict or locked in src/cli/studio/studio_proposals.cpp; today the message gives a count or
  the inner number of the note; check both texts in tests/cli/studio/roles/roles_check.cpp per FR-007 (partial)
