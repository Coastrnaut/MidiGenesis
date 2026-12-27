# Tasks: Cancel says when a request had already been sent

**Input**: Design documents from `/specs/4784-mg-4784-cancel-says-what-was-sent/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md

## Phase 1: Setup

- [x] T001 Read every text after a Cancel in src/gui/ai_verb_panel.cpp, src/gui/brief_editor.cpp, src/gui/ai_song_flow.cpp and src/orchestration/sentence_song.cpp

## Phase 2: Foundational

- [x] T002 The sentence in include/midigenesis/ai/verbs.h, for all three windows (FR-001)
- [x] T003 Each connection reports whether the request had left: src/ai/api_verb_route.cpp, src/gui/ai_verb_transport.h, src/gui/api_verb_transport.cpp, src/gui/cli_verb_transport.cpp (FR-003, FR-006)

## Phase 3: User Story 1 - Cancel of an AI verb names the possible charge (P1)

**Goal**: the verb page tells the truth. **Independent test**: `backlog.mg_4784.verb_page`

- [x] T004 [US1] Test in tests/gui/test_mg4805_last_look.cpp: Claude API and Claude Code, before and after (SC-001, SC-002)
- [x] T005 [US1] The three texts in src/gui/ai_verb_panel.cpp; the changed expectation in tests/gui/test_verb_reply_kept.cpp (FR-001, FR-002, FR-004)

## Phase 4: User Story 2 - Stop in the sentence window names it too (P1)

**Goal**: brief, Write, repair and closing. **Independent test**: `backlog.mg_4784.sentence_window`

- [x] T006 [US2] Test in tests/gui/test_proof_e_gui.cpp (SC-001, SC-002)
- [x] T007 [US2] Hand the fact on and record it as `request_left` ("written only with status `cancelled`, and only as `true`") in src/orchestration/sentence_song.cpp and src/orchestration/chart_repair.cpp (FR-005)
- [x] T008 [US2] The texts in src/orchestration/sentence_song.cpp and src/gui/brief_editor.cpp (FR-001, FR-002, FR-004, FR-005)

## Phase 5: User Story 3 - Cancel of a plan request names it too (P1)

**Goal**: the plan request. **Independent test**: `backlog.mg_4784.plan_request`

- [x] T009 [US3] Test in tests/gui/test_ai_song_flow.cpp (SC-001, SC-002)
- [x] T010 [US3] The sentence in front of today's text in src/gui/ai_song_flow.cpp (FR-001, FR-002, FR-004)

## Phase 6: Polish

- [x] T011 Register the tests in tests/qt/CMakeLists.txt
- [x] T012 Build; run the tests of quickstart.md. Logs (C:/GIT/MidiGenesis-tmp/w-4749/logs): test-green454.log, test-join3.log.
- [x] T013 The planted faults of quickstart.md, each red, then restored (SC-003)

## Dependencies & Execution Order

T001 to T003 first. The three stories are independent of each other. T012 and T013 last.

## Parallel Example

T005, T007 and T010 touch different files.

## Implementation Strategy

Phases 2 and 3 already correct the page that is used most.
