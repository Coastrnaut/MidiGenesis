# Tasks: A plan never retunes locked music

**Input**: Design documents from `/specs/4818-mg-4818-locked-tuning/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/locked-tuning.md

**Tests**: asked for by FR-008 and the lead's brief.

## Phase 1: Setup

- [ ] T001 Register the test program and its four tests in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `sameTuning` and `tuningName` in include/midigenesis/midi/tuning_table.h and src/midi/tuning_table.cpp

## Phase 3: User Story 1 - a new tuning is refused (P1)

**Goal**: no route changes the tuning over locked pitched music. **Independent Test**: `mg4818_locked_tuning_check rule`, `songs`.

- [ ] T003 [US1] Test every kind of lock, equal tunings, unreadable texts, another key and unlocking in one step in tests/core_standalone/mg4818_locked_tuning_check.cpp (FR-001, FR-002)
- [ ] T004 [US1] Test plan apply, change.commit, an assistant's change, MCP compile over a song and a project, and `mgl compile --base` in tests/core_standalone/mg4818_locked_tuning_check.cpp (FR-003, SC-001)
- [ ] T005 [US1] Add `pitchLocks` and the key `tuning` to `lockViolations` in src/orchestration/state.cpp (FR-001)
- [ ] T006 [US1] Add `tuningChangeText` and `lockKeyInWords` in src/orchestration/lock_check.cpp and use them in src/workspace/lock_rule.cpp, src/workspace/envelope.cpp, src/workspace/workbench_bridge.cpp, src/workspace/request_journal.cpp and src/orchestration/full_song_workflow.cpp (FR-002)

## Phase 4: User Story 2 - a plan without TUNING keeps it (P1)

**Goal**: the tuning stays and the person is told. **Independent Test**: `mg4818_locked_tuning_check commands`.

- [ ] T007 [US2] Test the kept text, the note and the sound of the locked lead in tests/core_standalone/mg4818_locked_tuning_check.cpp and tests/gui/test_mgl_editor.cpp (FR-004, FR-005, SC-002)
- [ ] T008 [US2] Keep the base's tuning and add the note `mgl.compile.tuning_kept` in src/mgl/compiler.cpp and src/mgl/diagnostic_registry.cpp (FR-004)
- [ ] T009 [US2] Show the note in src/gui/mgl_editor.cpp, src/gui/composer_workbench.cpp, src/cli/studio/studio_plan.cpp and src/mcp/tools/tool_support.h (FR-005)

## Phase 5: User Story 3 - a merge names it (P2)

**Goal**: the merge leaves the tuning out and says so. **Independent Test**: the merge part of `mg4818_locked_tuning_check songs`.

- [ ] T010 [US3] Test the merge with and without a lock in tests/core_standalone/mg4818_locked_tuning_check.cpp (FR-006)
- [ ] T011 [US3] Name the tuning in the refusals of src/workspace/selective_merge.cpp and src/workspace/merge_conflicts.cpp (FR-006)

## Phase 6: Polish

- [ ] T012 [P] Describe the rule in docs/mgl/README.md
- [ ] T013 Run the tests, both planted faults and the product guards after the shared build; no golden song changes (FR-007, FR-008, SC-003)
- [ ] T014 Renew the generated lists in resources/mgl and docs/mgl/grammar in the last commit

## Dependencies & Execution Order

T002 before T005; T005 before T006 and T011; T008 before T009; T013 after the build; T014 last. US2 and US3 need no other story.

## Implementation Strategy

US1 first (the promise of the lock), then US2, then US3; one commit each step.
