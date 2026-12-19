# Tasks: Branch from a favourite without stopping playback

**Input**: [spec.md](spec.md), [plan.md](plan.md), contracts/

**Tests**: the ledger acceptance test is required (FR traceability).

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0223.ac05_branch_create_keeps_playing_take` (program `favourite_branch_check`, pass text `favourite_branch_check: OK`) in tests/workspace_alternatives.cmake

## Phase 2: Foundational

- [X] T002 Declare SessionView, FavouriteBranchResult and branchFromFavourite (playback taken as a const reference) in include/midigenesis/workspace/favourite_branch.h

## Phase 3: User Story 1 - Branch while listening (P1)

- [X] T003 [US1] Implement branchFromFavourite in src/workspace/favourite_branch.cpp: createBranchFromVersion (Alternative), then set the view to the new branch name and id
- [X] T004 [P] [US1] Write tests/core_standalone/favourite_branch_check.cpp part 1: a playing candidate audition and a playing song; after creation the view names the new branch, its head is the named version, the transport snapshot and events are equal, only one branch record and one event more

## Phase 4: User Story 2 - Refusals keep everything as it was (P2)

- [X] T005 [US2] Extend tests/core_standalone/favourite_branch_check.cpp: unknown version, duplicate and empty branch names refused with view, playback and counts unchanged; nothing playing stays stopped

## Phase 5: Polish

- [X] T006 Build agent-ninja-release and run the feature test

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish. Test tasks marked [P] can be written beside the implementation tasks of
the same story (different file).

## Implementation Strategy

MVP is User Story 1; User Story 2 adds the refusal and nothing-written checks to the same test.
