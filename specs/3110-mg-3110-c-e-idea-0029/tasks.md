# Tasks: A song from a brief names the words it did not use

**Input**: Design documents from `specs/3110-mg-3110-c-e-idea-0029/`

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_3110.ac01_unused_words` and `cli.compose_unused_words` in tests/task_runs.cmake

## Phase 2: User Story 1 - The person learns which words had no effect (P1)

**Independent test**: pairs of briefs, planted composers.

- [ ] T002 [US1] Write tests/core_standalone/unused_brief_words_check.cpp: pairs, common words, options, title, longest brief, planted composers (FR-002, FR-003, FR-004, SC-001 to SC-004)
- [ ] T003 [US1] Add `unusedBriefWords` in include/midigenesis/composer/brief.h and src/composer/brief.cpp (FR-002, FR-003, FR-004)
- [ ] T004 [US1] Print the note and `unused_words` in `compose` in src/cli_ws/ws_cli.cpp (FR-001, FR-005, FR-006)
- [ ] T005 [US1] Write tests/cli/compose_unused_words.cmake (FR-001, FR-005)
- [ ] T006 [US1] Build, run, record in specs/3110-mg-3110-c-e-idea-0029/evidence/run.md

## Phase 3: Polish

- [ ] T007 Describe the note in docs/cli/README.md
- [ ] T008 Reviewed entry in tests/r6/end_user_paths/honesty-reasons.json

## Dependencies

T003 before T004; T002 and T005 before T006; T007 and T008 last.

## Implementation strategy

One story; it is the whole feature.
