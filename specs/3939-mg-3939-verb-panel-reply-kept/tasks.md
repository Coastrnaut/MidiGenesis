# Tasks: A paid AI reply that cannot be used is kept and shown

**Input**: Design documents from `specs/3939-mg-3939-verb-panel-reply-kept/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/kept-reply.md, quickstart.md

**Tests**: asked for by the ledger (three failures on two connections, planted faults), written with the code of their story.

## Phase 1: Setup

None.

## Phase 2: Foundational

- [x] T001 `include/midigenesis/ai/api_verb_route.h`, `src/ai/api_verb_route.cpp`: `SendOutcome::replyFile` and `replyFileComplete` ("the file equals the
  reply byte for byte"); the reply text, redacted, goes to `projects/<key>/replies/<call id>.txt` right after the provider has answered; the text is
  also returned when the call failed
- [x] T002 `src/gui/ai_verb_transport.h`, `src/gui/api_verb_transport.cpp`, `src/gui/cli_verb_transport.cpp`: the same two fields in `VerbSendResult`

## Phase 3: User Story 1 - the text of a refused reply is still there (P1)

**Goal**: show and copy, with reason and place.

**Independent test**: `test_verb_reply_kept`, the six rows.

- [x] T003 [US1] `tests/gui/test_verb_reply_kept.cpp`: check refused, candidate not stored, Apply refused by a lock, each over the API route and over the
  Claude Code route with stand-ins: text equal, message with reason and place, one request, song and locks unchanged; a failed call with
  text; an unreadable reply; a new song that cannot be stored; spoken names and keyboard focus of the new controls (FR-008)
- [x] T004 [US1] `src/gui/ai_verb_panel.h`, `src/gui/ai_verb_panel.cpp`: the last and the kept reply, the place text, `aiVerbReplyShow`, `aiVerbReplyCopy`,
  `aiVerbReplyText`; every branch of research D3; a store of candidates that cannot be opened is a refusal, not silence
- [x] T005 [US1] `src/gui/ai_new_song_window.cpp`: a song that cannot be stored keeps its reply in the panel

## Phase 4: User Story 2 - an unsaved reply is not lost by closing (P1)

**Goal**: one question before the only copy goes.

**Independent test**: `test_verb_reply_kept`, the cases for closing and sending.

- [x] T006 [US2] `tests/gui/test_verb_reply_kept.cpp`: folder that cannot be written; next Send, closing the window for a new song and the main window, each
  with No and with Yes; no question when the file is complete
- [x] T007 [US2] `src/gui/ai_verb_panel.cpp` (`mayLoseReply`), `src/gui/ai_new_song_window.cpp` (`reject`), `src/gui/mainwindow.cpp` (start of
  `closeEvent`)

## Phase 5: User Story 3 - the saved text stays private (P2)

**Goal**: redacted, outside the archive, deletable.

**Independent test**: the check of the API route and `test_verb_reply_kept`.

- [x] T008 [P] [US3] `tests/ai/budget/api_verb_route_check.cpp`: file with the reply; a reply with a key, an address and a path is redacted and reported as
  not complete; no file for a refused send; a folder that cannot be written changes nothing else in the outcome
- [x] T009 [US3] `src/gui/ai_verb_panel.cpp`: `aiVerbReplyDelete` with its question; `tests/gui/test_verb_reply_kept.cpp`: deletion, deletion that fails,
  and a portable archive of the song without any reply

## Phase 6: Polish

- [x] T010 `tools/repo_check/data/ux/capability-map.md`: rows for the new controls
- [x] T011 Build and run the tests of quickstart.md
- [x] T012 Plant the faults of quickstart.md, note which tests fail, take them back. Result: at 5c8867df96 each of a2 to a8 turned `test_verb_reply_kept` red (a6 also `core.api_verb_route`, a2 `test_ai_verbs_gui`); logs `C:/GIT/MidiGenesis-tmp/spec6-logs/one-answer/planted/<id>.log`, summary `C:/GIT/MidiGenesis-tmp/spec-handover/4260-resume/results-3939.md`; SC-005 in the new code is still owed (amendment 001)

## Dependencies

T001 → T002 → T004 → T005, T007, T009. T008 needs T001. T011, T012 last.

## Parallel opportunities

T008 touches other files than the panel.

## Implementation strategy

Story 1 alone already stops the loss. Story 2 closes the case of a full disk. Story 3 follows from the new file.

## Phase 7: Convergence

- [ ] T013 Plant amendment 001's SC-005 fault (the panel does not hand the reply to its answer box) on the merged code, confirm the six rows of `refusedReply` in `test_verb_reply_kept` fail, take it back and record the result as one line beside T012 per SC-005 (partial) (the plant for today's code: C:/GIT/MidiGenesis-tmp/spec-handover/nf3-plants-2026-12-30/planted-3939-sc005-panel-forgets.patch)
