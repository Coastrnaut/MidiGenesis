# Tasks: The consent says where answers are stored (MG-4398)

**Input**: Design documents from `specs/4398-mg-4398-consent-says-where-answers-are-stored/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/consent-text.md; MG-4374 on the same branch

**Tests**: a consent must be true, so each part of the approved words is tested; tests first, seen to fail without the sentence.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [X] T001 The constant with the sentence, not yet used by the text, include/midigenesis/qt/cli_studio_route.h (reader tick00, 2026-12-24: include/midigenesis/qt/cli_studio_route.h:162-164)

## Phase 2: Foundational

- [X] T002 A helper that opens the studio's main window over a song on disk with the stand-in for Claude Code, tests/gui/test_verb_reply_kept.cpp (reader tick00, 2026-12-24: test_verb_reply_kept Passed, gate 2)

## Phase 3: User Story 1 - The person knows what stays on the computer (P1)

**Goal**: the question holds the sentence.

**Independent Test**: the studio's own question box at the first **Send**.

- [X] T003 [US1] Test in the main window: the question box shows the sentence once, at the end; **Do not allow** starts nothing and stores no answer; a consent to the text without the sentence asks again; seen to fail without the sentence, tests/gui/test_verb_reply_kept.cpp (reader tick00, 2026-12-24: tests/gui/test_verb_reply_kept.cpp:551 questionSaysWhereAnswersAre; test_verb_reply_kept Passed)
- [X] T004 [P] [US1] Test of the exact text: the old part byte for byte (its fingerprint) and then the sentence, tests/qt/test_claude_cli_studio_route.cpp (reader tick00, 2026-12-24: tests/qt/test_claude_cli_studio_route.cpp:309; test_claude_cli_studio_route Passed)
- [X] T005 [US1] The consent text ends with the constant; the text that is sent, the limits and the place of the files stay (FR-006), src/qt/cli_studio_route.cpp (reader tick00, 2026-12-24: src/qt/cli_studio_route.cpp:400-409)

## Phase 4: User Story 2 - The sentence is true (P1)

**Goal**: what the words say holds on both studio ways.

**Independent Test**: one answer in the main window, then a look at the files.

- [X] T006 [US2] Test in the main window for a new song and for the tab AI verbs: 1 file with the whole answer in the data folder, no other file with the words around the chart, tests/gui/test_verb_reply_kept.cpp (reader tick00, 2026-12-24: tests/gui/test_verb_reply_kept.cpp:553 answersAreWhereTheQuestionSays; test_verb_reply_kept Passed)
- [X] T007 [US2] Test: after **Delete** in the library and after the song's folder is deleted the same file is unchanged, tests/gui/test_verb_reply_kept.cpp (reader tick00, 2026-12-24: answersAreWhereTheQuestionSays rows; test_verb_reply_kept Passed)
- [X] T014 [US2] Test: the AI fills in the brief, then **Write**: the draft holds the brief with the AI's words, up to one byte below 12 KB; from 12 KB on only the fingerprint and none of the words (FR-009), tests/gui/test_verb_reply_kept.cpp (reader tick00, 2026-12-24: tests/gui/test_verb_reply_kept.cpp:559 draftOfWriteHoldsTheBrief; test_verb_reply_kept Passed)
- [X] T013 [US2] Tests of what the song itself holds: nothing of the answer before Apply; after it the chart of the answer word for word to its last line, read again from the disk, for a new song and for the tab AI verbs; the draft of **Write** holds it without Apply. (FR-009), tests/gui/test_verb_reply_kept.cpp (reader tick00, 2026-12-24: tests/gui/test_verb_reply_kept.cpp:555-556 appliedSongHoldsTheChartText, draftOfWriteHoldsTheChartText; test_verb_reply_kept Passed)

## Phase 5: Polish

- [X] T008 [P] The guide says that the consent names the place and what removing a song does, docs/guides/privacy-security.md (reader tick00, 2026-12-24: docs/guides/privacy-security.md:169, :231, :286, :297, :589; docs.guide_privacy_security Passed)
- [X] T009 Planted fault `planted-4398-sentence-missing.patch`: exactly T003 and T004 fail, src/qt/cli_studio_route.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4398-plants-run-2026-12-24/planted-4398-sentence-missing.log: only questionSaysWhereAnswersAre and consentWordingIsTheApprovedText fail; baseline-6366e27a.log 2 of 2 passed)
- [ ] T010 Planted fault `planted-4398-answers-in-song-folder.patch` (Apply writes the whole answer into the song, as the model's name): exactly the rows of T006 and T007 fail, src/gui/ai_verb_panel.cpp
- [ ] T015 Planted faults `planted-4398-chart-not-word-for-word.patch` and `planted-4398-chart-loses-its-end.patch` (exactly the tests of T013 that find the chart), `planted-4398-brief-not-stored.patch` (the two stored rows of T014) and `planted-4398-long-brief-stored.patch` (its row of 12 KB), src/workspace/chart_project.cpp, src/orchestration/sentence_song.cpp
  Red tests by plant, in place of the brackets above (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d; box left open for a re-read): chart-not-word-for-word: the three rows of T013 that find the chart; chart-loses-its-end: these and `briefPartStoresTheNewSong`; brief-not-stored: the two stored rows of T014 and `briefPartStoresTheNewSong`; long-brief-stored: the row "12 KB: only a fingerprint".
- [X] T011 The tests of the changed areas and of lists, guides and rules pass with current programs, tests/qt/CMakeLists.txt (reader tick00, 2026-12-24: gate 2, .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed)
- [X] T012 The owner's yes to the final wording is passed on by the lead; the contract names the day, specs/4398-mg-4398-consent-says-where-answers-are-stored/contracts/consent-text.md (reader tick00, 2026-12-24: contracts/consent-text.md:15)

## Dependencies & Execution Order

T001 and T002, then the tests T003, T004, T006, T007, T013 and T014, then T005. T008 at any time. T009 to T011 and T015 after that. T012 is the lead's.

## Parallel Example

T004 (tests/qt) and T003 (tests/gui) are in different files. T008 needs no code.

## Implementation Strategy

User story 2 shows what is true today; user story 1 then says it. The wording is the owner's (T012).

## Gate 4c review (2026-12-25)

- T010 open: planted-4398-answers-in-song-folder-2026-12-24.log is red, but 6 rows fail, not exactly the T006/T007 rows (Apply is refused outright, 'model label must be ...', so T013 rows and newSongThatCannotBeStored fail too); the plant does not isolate the promise.
- T015 open: chart-not-word-for-word (3 chart rows) and long-brief-stored (1 row) are exact, but brief-not-stored fails 3 rows where 'the two stored rows of T014' were expected (briefPartStoresTheNewSong also fails), and chart-loses-its-end also fails briefPartStoresTheNewSong; logs in spec-handover/MG-4398-plants-run-2026-12-24/.
