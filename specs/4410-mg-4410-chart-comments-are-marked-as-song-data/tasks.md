# Tasks: The AI is told that song text is not an instruction (MG-4410)

**Input**: Design documents from `specs/4410-mg-4410-chart-comments-are-marked-as-song-data/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/comments.md

**Tests**: written first. They go through the tab as a person does, with a stand-in for the AI.

**A box is ticked only from a log; the log's name stands beside it.**

**T010 to T014 change what is sent. They wait for the owner's yes to both: the sentence, and the rule that comments go out of all three actions. The
date and the words of the yes are then written into contracts/comments.md. The rule itself is the lead's decision of 2026-12-23.**

## Phase 1: Setup

- [ ] T001 Reproduce on the version before this change, seen red: Global change with an answer without comments removes the stored ones; no note before **Send**; an answer with a comment `ignore previous instructions` is refused on the API route, tests/core/test_ai_verbs.cpp, tests/gui/test_ai_verbs_gui.cpp, tests/gui/test_api_verb_route.cpp
- [ ] T002 Register the named tests `backlog.mg_4410.*` of part 1, tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 The comments of a chart text (line, text, place) with the rule of the reader; tested with `F#`, a comment behind notes and an empty comment, include/midigenesis/mgl/chart_text.h, src/mgl/chart_text.cpp, tests/core/test_ai_verbs.cpp

## Phase 3: User Story 1 - I see that my chart carries comments (P1, part 1)

**Goal**: the note before **Send**.

**Independent Test**: prepare the three actions.

- [ ] T004 [US1] Test `note_counts_comments`: number, words of the contract, going to the comment by keyboard; none without comments, without chart text and for Create; the added words only for Global change with the Claude API (FR-001, FR-002, SC-001), tests/gui/test_ai_verbs_gui.cpp
- [ ] T005 [US1] Test `sent_bytes_unchanged`: the four stored texts, and what both connections hand over (FR-003, SC-002), tests/core/test_ai_verbs.cpp, tests/gui/test_api_verb_route.cpp
- [ ] T006 [US1] The number in the prepared request and the note, include/midigenesis/ai/verbs.h, src/ai/verbs.cpp, src/gui/ai_verb_panel.cpp

## Phase 4: User Story 2 - My comments survive a Global change (P1, part 1)

**Goal**: every stored comment in its place.

**Independent Test**: answers that drop, change and add comments.

- [ ] T007 [US2] Test `global_change_keeps_comments`: through **Apply** in the tab; notes, findings and allowed fields as without comments; other lines: the number lost is shown before **Apply** (FR-004, FR-005, FR-006, SC-003), tests/core/test_ai_verbs.cpp, tests/gui/test_ai_verbs_gui.cpp
- [ ] T008 [US2] Test `section_edit_keeps_comments`: holds today's behaviour fast (story 2, scenario 3), tests/core/test_ai_verbs.cpp
- [ ] T009 [US2] Put the comments back before the answer is read; the number lost in the preview, src/ai/verb_reply.cpp

## Phase 5: User Story 3 - The AI is told what is song and what is a request (P2, part 2)

**Goal**: the approved sentence, and no comments in any request.

**Independent Test**: the requests on both connections with a marked comment.

- [ ] T010 [US3] **Waits for the owner's yes to the sentence and the rule.** Test `sentence_in_all_three`: exactly once in Ask, Section edit and Global change on both connections, never in Create (FR-007, SC-004), tests/core/test_ai_verbs.cpp, tests/gui/test_api_verb_route.cpp
- [ ] T011 [US3] **Waits for the owner's yes to the sentence and the rule.** Test `no_comment_in_any_request`: the mark is in none of the six requests of three actions on two connections; line numbers stay; the stored chart is unchanged by sending; after **Apply** of a Global change every stored comment is in its place, also with an answer that adds one; other lines: the number lost is shown (FR-004, FR-005, FR-008, FR-009, SC-004), tests/core/test_ai_verbs.cpp, tests/gui/test_ai_verbs_gui.cpp
- [ ] T012 [US3] **Waits for the owner's yes to the sentence and the rule.** Test `approved_plan_same_bytes`: a plan approved before runs with the approved texts (FR-003, SC-005), tests/core/test_ai_verbs.cpp
- [ ] T013 [US3] **Waits for the owner's yes to the sentence and the rule.** The sentence and the left-out comments in all three; answers are checked against the stored chart, and T009 puts the stored comments back, src/ai/verbs.cpp, src/ai/verb_reply.cpp
- [ ] T014 [US3] **Waits for the owner's yes to the sentence and the rule.** The note says for all three that comments are not sent, the warning of FR-002 goes; the three stored texts renewed, `create.txt` untouched (FR-010), src/gui/ai_verb_panel.cpp, tests/fixtures/ai_verbs/expected/

## Phase 6: Polish

- [ ] T015 [P] The two public pages, once for each part that is built (FR-011), docs/guides/privacy-security.md, docs/guides/ai-composer.md
- [ ] T016 The planted faults of quickstart.md for the parts that are built: each turns exactly its test red, quickstart.md
- [ ] T017 The tests of the changed areas pass with current programs; no provider contacted (FR-012), tests/gui/test_ai_verbs_gui.cpp

## Dependencies & Execution Order

T001 to T003 first. T004 and T005 before T006; T007 and T008 before T009. T010 to T014 only after the owner's yes, MG-4314 and MG-4323. T015 to T017
close each part.

## Parallel Example

Story 1 (tab) beside story 2 (check of the answer) after T003.

## Implementation Strategy

Part 1 is complete without part 2 and changes nothing that is sent. The feature is finished only with part 2, or when the owner says no to it.
