# Tasks: An unstored first answer says that a request was sent (MG-4998)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/window-text.md
**Tests**: required (FR-005); Qt Test offscreen, stand-in model, temporary store.

## Phase 1: Foundational

- [ ] T001 In src/gui/context_action_dialog.h and .cpp: `sent_`, reset with `asked_`, taken from the reply's `requests` (all started ones when the connection returns an error) (research R5).

## Phase 2: User Story 1 - I learn that a request was sent and may be charged (P1)

**Independent test**: a stand-in model whose first answer arrives while a trigger makes storing fail.

- [ ] T002 [US1] `sentText` before MG-4448's sentence and in place of "Not created" (contracts/window-text.md) (FR-001, FR-002)
- [ ] T003 [US1] Slot `firstStoreFails` in tests/gui/test_mg4400_earlier_answers_listed.cpp [planted: `sentText` left out before MG-4448's sentence]
- [ ] T004 [US1] Slot `noAnswerStoreFails` in the same file [planted: "Not created: %1" whatever was sent]
- [ ] T004a [US1] The plural: `refusedBeforeUnstored` and `onlyRefusedEndNotRecorded` in the same file expect the number [planted: always "1 request"]

## Phase 3: User Story 2 - Nothing sent, nothing changes (P2)

- [ ] T005 [US2] Slot `offlineStoreFails` in the same file [planted: the condition `sent_ == 0` dropped]

## Phase 4: Polish

- [ ] T006 Register the three slots in tests/qt/CMakeLists.txt (backlog.mg4998.*)
- [ ] T007 Run each planted fault once: exactly its own tests turn red; name the log
- [ ] T008 docs/guides/ai-composer.md: the window says how many requests were sent
- [ ] T009 Targeted run: backlog.mg4998.*, backlog.mg4400.*, backlog.mg_4448.*, test_context_ai_actions; name the log

## Dependencies

T001 → T002 → T003 to T005 → T006 → T007 → T009. US2 depends only on T002's condition.
