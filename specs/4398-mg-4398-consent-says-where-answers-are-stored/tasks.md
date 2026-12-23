# Tasks: The consent says where answers are stored (MG-4398)

**Input**: Design documents from `specs/4398-mg-4398-consent-says-where-answers-are-stored/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/consent-text.md; MG-4374 on the same branch

**Tests**: a consent must be true, so both halves of the sentence are tested; tests first, seen to fail without the sentence.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [ ] T001 The constant with the sentence, not yet used by the text, include/midigenesis/qt/cli_studio_route.h

## Phase 2: Foundational

- [ ] T002 A helper that opens the studio's main window over a song on disk with the stand-in for Claude Code, tests/gui/test_verb_reply_kept.cpp

## Phase 3: User Story 1 - The person knows what stays on the computer (P1)

**Goal**: the question holds the sentence.

**Independent Test**: the studio's own question box at the first **Send**.

- [ ] T003 [US1] Test in the main window: the question box shows the sentence once, at the end; **Do not allow** starts nothing and stores no answer; a consent to the text without the sentence asks again; seen to fail without the sentence, tests/gui/test_verb_reply_kept.cpp
- [ ] T004 [P] [US1] Test of the exact text: the old part byte for byte (its fingerprint) and then the sentence, tests/qt/test_claude_cli_studio_route.cpp
- [ ] T005 [US1] The consent text ends with the constant; the text that is sent, the limits and the place of the files stay (FR-006), src/qt/cli_studio_route.cpp

## Phase 4: User Story 2 - The sentence is true (P1)

**Goal**: both halves hold on both studio ways.

**Independent Test**: one answer in the main window, then a look at the files.

- [ ] T006 [US2] Test in the main window for a new song and for the tab AI verbs: 1 file with the whole answer in the data folder, 0 files with its text in the song's folder (with a control that the search finds a text that is there), tests/gui/test_verb_reply_kept.cpp
- [ ] T007 [US2] Test: after **Delete** in the library and after the song's folder is deleted the same file is unchanged, tests/gui/test_verb_reply_kept.cpp
- [ ] T013 [US2] Tests of what the song itself holds: nothing of the answer before Apply; after it the chart of the answer word for word, read again from the disk, for a new song and for the tab AI verbs; the draft of **Write** holds it without Apply. They stay true with either wording, tests/gui/test_verb_reply_kept.cpp

## Phase 5: Polish

- [ ] T008 [P] The guide says that the consent names the place and what removing a song does, docs/guides/privacy-security.md
- [ ] T009 Planted fault `planted-4398-sentence-missing.patch`: exactly T003 and T004 fail, src/qt/cli_studio_route.cpp
- [ ] T010 Planted fault `planted-4398-answers-in-song-folder.patch`: exactly T006 and T007 fail, src/gui/ai_verb_panel.cpp
- [ ] T011 The tests of the changed areas and of lists, guides and rules pass with current programs, tests/qt/CMakeLists.txt
- [ ] T012 The owner's yes to a wording that is true for the chart too is passed on by the lead; the contract names the day, specs/4398-mg-4398-consent-says-where-answers-are-stored/contracts/consent-text.md

## Dependencies & Execution Order

T001 and T002, then the tests T003, T004, T006 and T007, then T005. T008 at any time. T009 to T011 after that. T012 is the lead's.

## Parallel Example

T004 (tests/qt) and T003 (tests/gui) are in different files. T008 needs no code.

## Implementation Strategy

User story 2 shows what is true today; user story 1 then says it. The wording is the owner's (T012).
