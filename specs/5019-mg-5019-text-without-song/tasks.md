# Tasks: A text typed without a song isn't lost at the close (MG-5019)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/messages.md](contracts/messages.md), [quickstart.md](quickstart.md)

**Tests**: asked for in the feature description; written first.

## Phase 1: Setup

No setup: the test program takes new files by itself.

## Phase 2: Foundational

- [ ] T001 Give the kept texts a folder when no song is open: `unsaved-texts` beside the recovery copy, made with the first file, in src/gui/mainwindow.h and src/gui/mainwindow.cpp

## Phase 3: User Story 1 - The text is kept and the person knows where (P1)

**Goal**: a typed plan text or brief is in a file, and the message has the whole path.

**Independent Test**: start without a song, type both texts, close, compare.

- [ ] T002 [US1] Show the loss: both texts typed, closed, compared with the named files; nothing typed leaves no file; a second close names the first file; a plan in a saved project file isn't kept again, in tests/gui/test_mg5019_text_without_song.cpp
- [ ] T003 [US1] Name the texts that a window without a song holds, and say where each is kept, in src/gui/mainwindow.cpp

- [ ] T011 [US1] Give a file its name only when nothing has that name, with the program's number in it, and test a file that appears meanwhile, in src/gui/mainwindow.cpp and tests/gui/test_mg5019_text_without_song.cpp

## Phase 4: User Story 2 - No file can be written (P1)

**Goal**: the person decides before a text is lost.

**Independent Test**: put a file where the folder should be, close, look at the question.

- [ ] T004 [US2] A folder that takes no file and a text with an access key: the question, its preset answer, both answers, in tests/gui/test_mg5019_text_without_song.cpp
- [ ] T005 [US2] Say why a text has no file, with the sentences of contracts/messages.md, in src/gui/mainwindow.cpp

## Phase 5: User Story 3 - Windows ends the session (P2)

**Goal**: the text is kept without a question, and the next start says where.

**Independent Test**: type, end the session, start twice.

- [ ] T006 [US3] End the session with a typed text that has an access key; the next start names the file, the one after it doesn't, in tests/gui/test_mg5019_text_without_song.cpp
- [ ] T007 [US3] Remember the paths at the end of a session, name those that still exist at the next start, and forget them, in src/gui/mainwindow.cpp

- [ ] T012 [US3] One settings entry per window, all read at the next start, with a test of two windows, in src/gui/mainwindow.cpp and tests/gui/test_mg5019_text_without_song.cpp

## Phase 6: Polish

- [ ] T008 Name the folder in docs/guides/professional.md
- [ ] T009 Plant eight faults and record the red results: no text named without a song; an empty brief kept as a text; the path left out of the message; the paths not remembered at a sign-out; the paths not forgotten; a plan in a saved project file kept again; a file that appeared meanwhile replaced; one settings entry for all windows
- [ ] T010 Run the tests of quickstart.md and `ctest --preset agent-ninja-product`; record the logs

## Dependencies

T001 → T003, T005, T007. Each test is red before the code of its story. T009 and T010 need a build.

## Parallel example

None: the stories share one source file and one test file.

## Implementation strategy

Story 1 stops the loss. Stories 2 and 3 are small and go in with it.
