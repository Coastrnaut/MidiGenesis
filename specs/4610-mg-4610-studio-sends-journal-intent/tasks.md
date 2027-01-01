# Tasks: Studio sends leave a trace before they start (MG-4610)

**Tests**: required, written first. Stand-in program only. Boxes are ticked from a named log. T001 to T009, T011, T012 and T014 moved to MG-4789; T010, T013 and T015 to T026 are MG-5228's now (table in spec.md). The numbers aren't
used again.

## Phase 1: User Story 3 - The panel says that the answer couldn't be saved (P1)

- [ ] T027 [P] [US3] Red test: `reply_saved` in the records of a finished, a stopped, a written and an empty case, in tests/qt/test_claude_cli_mg4067_reply_kept.cpp
- [x] T028 [P] [US3] Red test `claudeCodeAnswerNotSaved` (finished send, words beside the answer, one start) in tests/gui/test_verb_reply_kept.cpp
- [x] T033 [P] [US3] Test `fiveTries` in the slot `cancelKeepsUnused` of tests/qt/test_claude_cli_mg4067_reply_kept.cpp: the same five tries with the answer saved and not saved give the same refusals, calls left, numbers and starts (FR-021,
  scenario 5)
- [x] T029 [US3] Write `reply_saved: false` in src/qt/cli_studio_route.cpp (FR-019)
- [x] T030 [US3] Set `replyStoreFailed` in src/gui/cli_verb_transport.cpp (FR-019)

## Phase 2: User Story 4 - Such a call is named once more (P2, waits for the owner's yes)

- [ ] T031 [US4] Name the call once at the opening of its song, unless the text was kept, in src/qt/cli_studio_route.cpp and src/gui/cli_verb_transport.cpp, with cases in tests/gui/test_mg5228_send_records.cpp (FR-022)

## Phase 3: Polish

- [ ] T032 Run the quickstart's tests; plant the faults of spec.md; converge

## Dependencies

T027 and T028 first, then T029 and T030. T031 after the owner's yes. T032 last.
