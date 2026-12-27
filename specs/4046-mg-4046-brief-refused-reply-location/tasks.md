# Tasks: The brief part says where it saved a reply that was not used

**Input**: Design documents from `specs/4046-mg-4046-brief-refused-reply-location/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/saved-reply-message.md

**Tests**: required (ledger criteria with a planted failure).

## Phase 1: Setup

- [x] T001 Check that MG-3939 is on this branch and `refusedReply` in `tests/gui/test_verb_reply_kept.cpp` passes

## Phase 2: Foundational

- [X] T002 The list of saved replies in `ProofEPanel` (`src/gui/brief_editor.h`, `src/gui/brief_editor.cpp`): file "empty when it could not be saved", complete; filled by the dispatcher, emptied when a send starts
- [X] T003 The path also for a stopped send in `src/gui/cli_verb_transport.cpp` (FR-007)

## Phase 3: User Story 1 - The message shows where the reply is (Priority: P1)

**Goal**: path and button. **Independent test**: a reply that is no brief, over both routes.

- [X] T004 [US1] Test `briefReplyIsNamed` in `tests/gui/test_verb_reply_kept.cpp` for the Claude API, for Claude Code and in the window for a new song: reason and path, the file holds the reply, one request, song unchanged, no path in the record of the run; the button by keyboard opens the folder once
- [X] T005 [US1] Tests `everyReplyOfASendIsListed` (repair declined, repair refused), `failedOrStoppedSendWithText`, `usedReplyIsNotNamed` and `privatePartsRemoved` in `tests/gui/test_proof_e_gui.cpp`; `stoppedCodeSendKeepsThePlace` in `tests/gui/test_verb_reply_kept.cpp` (FR-007)
- [X] T006 [US1] Message, result lines and button in `src/gui/brief_editor.cpp` (FR-001, FR-002, FR-003, FR-005, FR-006)

## Phase 4: User Story 2 - No path to a file that is not there (Priority: P1)

**Goal**: the truth when there is no file. **Independent test**: a folder that cannot be written.

- [X] T007 [US2] Test `unsavedBriefReply` in `tests/gui/test_verb_reply_kept.cpp`: the folder of the replies cannot be written (FR-004)
- [X] T008 [US2] Tests `savedReplyThatIsGone` (file gone before the message; folder gone before the button; the system refuses) and `sendWithoutText` in `tests/gui/test_proof_e_gui.cpp` (FR-004, FR-006, FR-008)
- [X] T012 [US1] Test `longPathWraps` in `tests/gui/test_proof_e_gui.cpp` and the places to wrap in `src/gui/brief_editor.cpp` (FR-010)
- [X] T009 [US2] The look at the file and the message of the button in `src/gui/brief_editor.cpp`

## Phase 5: Polish

- [x] T010 Run the tests of quickstart.md; all pass
- [x] T011 Plant the faults of quickstart.md one by one, note which test fails, take each back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4046-results.md` (result: 6 of 6 tests of quickstart.md passed, planted faults caught: 4046a by everyReplyOfASendIsListed, failedOrStoppedSendWithText, privatePartsRemoved and more; 4046b by savedReplyThatIsGone; 4046c by everyReplyOfASendIsListed, savedReplyThatIsGone, unsavedBriefReply and more; 4046d by stoppedCodeSendKeepsThePlace; 4046e by cancelKeepsUnused; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4046-results.md)

## Dependencies

T002 before T006 and T009. T003 is on its own. Nothing else runs in parallel: one source file.

## Strategy

Story 1 and the look at the file belong together: a path that is wrong would be worse than none.
