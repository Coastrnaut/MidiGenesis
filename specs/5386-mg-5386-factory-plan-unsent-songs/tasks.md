# Tasks: factory plan takes the unsent songs of an old run folder itself

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/command.md](contracts/command.md)

**Tests**: written first; the run without the code must be red.

## Phase 1: Setup

- [ ] T001 Register the test program `factory_take_over_check` in tests/core/CMakeLists.txt (tests `backlog.mg_5386.*`)

## Phase 2: Foundational

- [ ] T002 [P] Test the note: missing, readable, unreadable, wrong shape; the taken group; the texts, in tests/core_standalone/factory_unsent_check.cpp
- [ ] T003 Add `TakenOver` and `takenOver` (reading `taken-over.json`), the group `taken` and the texts in include/midigenesis/ai/factory.h and src/ai/factory/factory_guards.cpp

## Phase 3: User Story 1 - The new plan takes the unsent songs itself (P1)

**Goal**: a plan with exactly the surely unsent songs. **Independent test**: sent, uncertain and unsent songs in one folder; read the new plan.

- [ ] T004 [US1] Test the plan and its refusals in tests/core_standalone/factory_take_over_check.cpp
- [ ] T005 [US1] Pin `taken_from` and drop other songs on later commands in src/ai/factory/factory_run.cpp (`planRun`) and src/ai/factory/factory_guards.cpp (`onlyPlanned`)
- [ ] T006 [US1] Add `--unsent-from` with its output and refusals in src/cli/factory_batch_cli.cpp

## Phase 4: User Story 3 - No moment in which both folders can send a song (P1)

**Goal**: the note first, then the approval. **Independent test**: end the program at three points, start both folders in both orders.

- [ ] T007 [US3] Test the approval: song sent meanwhile, taken by another plan, folder in use, note not writable, approval repeated, in tests/core_standalone/factory_take_over_check.cpp
- [ ] T008 [US3] Test the three stops with a child process, both orders each, in tests/core_standalone/factory_take_over_check.cpp
- [ ] T009 [US3] Write the note under the claim (`takeOver`) in src/ai/factory/factory_watch.cpp
- [ ] T010 [US3] Call it as the last step before `consent.json` is stored in src/ai/factory/factory_run.cpp (`writeConsent`)

## Phase 5: User Story 2 - The old folder no longer sends these songs (P1)

**Goal**: run, rerun and interleave refuse. **Independent test**: count the starts after the approval.

- [ ] T011 [US2] Test run, rerun, interleave and a note that appears during a run, in tests/core_standalone/factory_take_over_check.cpp
- [ ] T012 [US2] Refuse before the first start and in the last look before each start in src/ai/factory/factory_run.cpp; look at every run before the first start of an interleave in src/ai/factory/factory_interleave.cpp
- [ ] T013 [US2] Name the taken songs in `factory status` in src/cli/factory_batch_cli.cpp

## Phase 6: Polish

- [ ] T014 Test the whole way with the stand-in program in tests/cli/factory/test_factory_way_on.cpp
- [ ] T015 [P] Describe the command in docs/cli/README.md
- [ ] T016 [P] Keep the planted faults as patches in this folder; don't build them
- [ ] T017 Run [quickstart.md](quickstart.md); check sums of older plans unchanged

## Phase 7: Mends after the outside read (closeout/reads-night-2.md, section 16)

- [ ] T018 Test each mend first, and one case for each look of the old folder, in tests/core_standalone/factory_take_over_check.cpp and tests/core_standalone/factory_unsent_check.cpp
- [ ] T019 Build the note from one reading, compare the plan and the run id, withdraw the old approval, keep the copy (FR-012, FR-013, FR-015) in src/ai/factory/factory_watch.cpp
- [ ] T020 Take over again at every approval, and look from the new folder before each start (FR-014) in src/ai/factory/factory_run.cpp and src/ai/factory/factory_guards.cpp; an interleave refuses the new folder anyway
- [ ] T021 Refuse a mock plan that takes from a real one (FR-016), and count a song as sent when the route doesn't know (factory_run.cpp)
- [ ] T022 The limits in the same words in the output, the guide and the spec (FR-017); the refusals in contracts/command.md

## Phase 8: Mends after the second outside read (closeout/reads-night-2.md, section 19)

- [ ] T023 Test each mend first in tests/core_standalone/factory_take_over_check.cpp and tests/core_standalone/factory_unsent_check.cpp
- [ ] T024 Store the approval of a taken-over folder under a name of its own, and ask `approvalFile` in every reader (FR-013) in src/ai/factory/factory_guards.cpp, src/ai/factory/factory_run.cpp and src/ai/factory/factory_watch.cpp
- [ ] T025 Bind the new approval to its place (FR-014) in src/ai/factory/factory_run.cpp and src/ai/factory/factory_guards.cpp
- [ ] T026 Write only what changes, and move the approval on a disk without exclusive rename, in src/ai/factory/factory_watch.cpp
- [ ] T027 `factory status` reads the note once; the next step says "not known" when the route doesn't know; the texts of the table in section 19

## Phase 9: Mends after the third look (closeout/reads-night-2.md, section 38)

- [ ] T028 `factory status` takes the text about a damaged note from the note that it read, in src/cli/factory_batch_cli.cpp and src/ai/factory/factory_guards.cpp
- [ ] T029 Test the copy's refusal, the approval in the moment of a take-over, a taken song that was started all the same, a song refused right before its start, and the place of an approval, in tests/core_standalone/factory_take_over_check.cpp
- [ ] T030 The missing texts in contracts/command.md and in the list for the owner

## Phase 10: Mends after the outside read of the whole (closeout/reads-low-8.md)

- [ ] T031 Test another cap in the new folder's plan, another folder in its place, and a copy put back into its first place, in tests/core_standalone/factory_take_over_check.cpp (`backlog.mg_5386.approval`, `backlog.mg_5386.new_folder`)
- [ ] T032 Know the new folder by its run id and place, not by the plan's check sum (FR-009), in src/ai/factory/factory_watch.cpp and src/ai/factory/factory_guards.cpp
- [ ] T033 Name the ways to pay twice that stay, in the spec

## Phase 11: Mend after the outside read of the mends (closeout/reads-low-12.md)

- [ ] T034 Test two plans of the same second in one place, in tests/core_standalone/factory_take_over_check.cpp (`backlog.mg_5386.approval`), and the form of the run id, in tests/core_standalone/factory_run_check.cpp (`core.factory_run`)
- [ ] T035 A run id that is never the same twice, in src/ai/factory/factory_run.cpp and docs/cli/README.md

## Dependencies

T001 to T003 come first. US1 before US3 (a plan is needed to approve), US3 before US2 (a note is needed to refuse). T014 needs all three. T015 and T016 can go beside each other.

## Implementation strategy

No part of this is useful or safe alone: without US3 and US2 the plan of US1 allows a double payment. All three stories join together, and only with MG-5375 (ruling 578).
