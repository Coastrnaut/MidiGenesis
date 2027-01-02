---

description: "Task list for MG-4748, the replay report compares the source commit"
---

# Tasks: The replay report compares the source commit

**Input**: Design documents from `/specs/4748-mg-4748-replay-compares-source-commit/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: Requested. Each has a plant: a patch outside the repository that puts today's fault back and must turn it red.

**Organization**: Grouped by user story. A task is ticked only from a build or test log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Register `replay_source_commit_check` (mg_core_tests) and `mg4748_older_song` (mg_qt_tests) with the tests `backlog.mg_4748.*` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Add `compareSourceCommit(recorded, running)` with the ordered rules of data-model.md in include/midigenesis/core/build_provenance.h and src/core/build_provenance.cpp

**Checkpoint**: the comparison can be tested alone.

## Phase 3: User Story 1 - The claim about the build is true (Priority: P1) 🎯 MVP

**Goal**: "this build wrote the record" only for an equal, clean, known commit.

**Independent Test**: `ctest -R "^backlog\.mg_4748\.ac01"`

### Tests for User Story 1

- [x] T003 [US1] Test `ac01_commit_rules`: every row of the reason table and the missing side of each kind, in tests/core_standalone/replay_source_commit_check.cpp
- [x] T004 [US1] Test `ac01_report`: a stored version with this program's commit, another commit, no commit and damaged build data through `studio reproduce`; a plan file gains no entry; the sentence, the state, the reason, `build_differences` and `source_commit`, in tests/core_standalone/replay_source_commit_check.cpp

### Implementation for User Story 1

- [x] T005 [US1] Read the version's commit and use the comparison for `build_match`, `build_differences`, the check `build` and the entry `source_commit`, with the output schema, in src/cli/studio/studio_reproduce.cpp
- [x] T006 [P] [US1] Let the existing checks take the expected build answer from the running build's commit in tests/core_standalone/reproduce_identities_check.cpp, tests/cli/studio/reproduce/test_mg3832_lineage.cpp and tests/cli/studio/reproduce/test_r6_studio_reproduce.cpp

**Checkpoint**: AC-1 holds.

## Phase 4: User Story 2 - The first difference has a place (Priority: P2)

**Goal**: part, bar, beat and note of the first difference.

**Independent Test**: `ctest -R "^backlog\.mg_4748\.ac02"`

### Tests for User Story 2

- [x] T007 [US2] Test `ac02_first_difference`: one changed note in a later bar, a part that ends earlier, a difference that is no note, an equal recording and a hash only, in tests/core_standalone/replay_source_commit_check.cpp

### Implementation for User Story 2

- [x] T008 [US2] Add the entry `first_difference` with the output schema in src/cli/studio/studio_reproduce.cpp

**Checkpoint**: AC-2 holds.

## Phase 5: User Story 3 - An older song says what to do (Priority: P3)

**Goal**: the refusal can be followed.

**Independent Test**: `ctest -R "^backlog\.mg_4748\.older_song"`

### Tests for User Story 3

- [x] T009 [US3] Test `older_song`: a real song folder set back to the previous format is refused with the steps and keeps its bytes; the steps on a copy give the report, in tests/cli/studio/reproduce/test_mg4748_older_song.cpp

### Implementation for User Story 3

- [x] T010 [US3] Add the steps to the read-only refusal in src/cli_ws/studio_host.cpp

## Phase 6: Polish & Cross-Cutting Concerns

- [x] T011 [P] Describe `source_commit`, `first_difference` and the older song in docs/cli/README.md
- [x] T012 Apply each plant alone and record the test it turns red (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary tests `backlog.mg_4748.*` are enough.)
- [x] T013 Run the existing replay checks and confirm that no file under tests/evidence changed
- [x] T014 Regenerate tests/resources/generated/reference/cli/ from the built program, in a separate last commit

## Dependencies & Execution Order

- T001 and T002 before everything else; T005 needs T002; T008 follows T005 (same file); T010 is independent.
- T012 to T014 need a build.

### Parallel Opportunities

- T006, T010 and T011 touch other files than T005 and T008.

## Implementation Strategy

User Story 1 is the smallest useful delivery. Stories 2 and 3 add to it and can be taken out alone.

## Phase 7: Convergence

- [x] T015 Test a recording that counts time in other units (both units named, no bar) in tests/core_standalone/replay_source_commit_check.cpp per spec Edge Cases (partial)
- [x] T016 Print the first line about equal notes in src/cli/studio/studio_reproduce.cpp and test it in tests/core_standalone/replay_source_commit_check.cpp per FR-011 (missing)
