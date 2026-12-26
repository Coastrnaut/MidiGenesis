# Tasks: An unstored first answer says that a request was sent (MG-4998)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/window-text.md
**Tests**: required (FR-005); Qt Test offscreen, stand-in model, temporary store.

## Phase 1: Foundational

- [ ] T001 In src/gui/context_action_dialog.h add the count of arrived answers (`arrived_`, reset with `asked_` in createCandidates) and in src/gui/context_action_dialog.cpp wrap `shown.onAnswer` in the seam lambda so each hand-over raises it before passing it on (research R2).

## Phase 2: User Story 1 - I learn that a request was sent and may be charged (P1)

**Independent test**: a stand-in model whose first answer arrives while a trigger makes storing fail.

- [ ] T002 [US1] In storeCandidates (src/gui/context_action_dialog.cpp), when `!v.ok()`, no unfinished record and `asked_ > 0`, show the contract text (singular for 1, plural for N; "No answer could be stored: <reason>." when `arrived_ == 0`) instead of "Not created: %1" (FR-001, FR-002); the Create button and the ctx.stale refresh as today.
- [ ] T003 [US1] Slot `firstStoreFails` in tests/gui/test_mg4400_earlier_answers_listed.cpp: the trigger on `candidate.stored` from the first answer; the model is asked once; the text starts "1 request was sent to the AI and may be charged. Its answer arrived but could not be stored: " and contains "no space left" and "Nothing is sent again by itself."; it never contains "Not created".
- [ ] T004 [US1] Slot `noAnswerStoreFails` in the same file: after one request the stand-in model returns no usable answer and the store's write of the action's request record fails (trigger on the `events` insert that follows the request), so no answer is handed over; the text says the request was sent and "No answer could be stored: " and never "arrived".
- [ ] T004a [US1] Slot `severalSentStoreFails` in the same file: three alternatives, answers 1 and 2 refused by the stand-in (not stored, as MG-4400's refused answers), the store of answer 3 fails; the text starts "3 requests were sent to the AI and may be charged. Their answers arrived" and the model is asked 3 times. If the service lists the refused answers as unfinished (MG-4400 path), the slot records that the plural case is covered by MG-4400's text instead and research.md R4 says so.

## Phase 3: User Story 2 - Nothing sent, nothing changes (P2)

- [ ] T005 [US2] Slot `offlineStoreFails` in the same file: the offline route with the same trigger; the text starts "Not created: " and the model is never asked.

## Phase 4: Polish

- [ ] T006 Register the three slots in tests/qt/CMakeLists.txt with the mg4400 foreach (backlog.mg4998.*).
- [ ] T007 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4998/ with README.txt: reason-alone ("Not created: %1" kept after a request: T003 red), arrived-not-counted (arrived_ never raised: T003 red), charge-when-nothing-sent (the condition `asked_ > 0` dropped: T005 red).
- [ ] T008 Syntax check of the changed .cpp files against a shared compile_commands; feature.json back to the base; the wording listed for the owner.

## Status (2026-12-26, written, not built)

- Code f6f81db349, tests e181e956d5; syntax check (cl /Zs) OK for both changed .cpp files. No box is ticked before a build log.
- T004 is written with an unreadable answer from the stand-in (it comes back but is never handed over), not a store trigger;
  the effect named in T004 is the same (sent, nothing handed over).
- T004a (the plural slot) is not yet written; it stays open.
- Plants: three in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4998/ with README.txt; git apply --check passed.

## Dependencies

T001 → T002 → T003/T004/T004a/T005 → T006 → T007 → T008. US2 depends only on T002's condition.

## Implementation Strategy

US1 is the MVP; US2 is its guard. Nothing is built here; a shared build runs the tests and plants after gate 7.
