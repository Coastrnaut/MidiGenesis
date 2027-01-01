# Tasks: The consent question names the song by its title

**Input**: Design documents from `specs/5020-mg-5020-consent-names-the-song/`

**Tests**: asked for by the lead's brief; `aYesToAnotherTextAsksAgain` checks the question's text.

## Phase 1: Setup

- [ ] T001 Read what the stored consent is compared with, in `src/ai/api_verb_route.cpp`; note it in `specs/5020-mg-5020-consent-names-the-song/research.md`

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - The person knows which song it is (P1)

**Goal**: the question names the song by its title.

**Independent test**: a first request for a song with a title; read the question.

- [ ] T002 [US1] Test: the question of `aYesToAnotherTextAsksAgain` holds the title and is plain text, in `tests/gui/test_api_verb_route.cpp` (FR-001, FR-004, SC-001)
- [ ] T003 [US1] Test `consentQuestionNamesTheSong`: no title, spaces only, line breaks, markup, exactly 120 and more than 120 characters, a new title, two songs with one title, in `tests/gui/test_api_verb_route.cpp` (FR-002 to FR-005, SC-002, SC-003)
- [ ] T004 [US1] `shownSongName` and the plain question box in `src/gui/api_verb_transport.h` and `src/gui/api_verb_transport.cpp` (FR-001 to FR-005)

## Phase 4: Polish

- [ ] T005 Build, and run the test of `specs/5020-mg-5020-consent-names-the-song/quickstart.md`; name the log in the report
- [ ] T006 Run the planted faults P1 to P3 of `specs/5020-mg-5020-consent-names-the-song/plan.md`: the named test turns red each time

## Dependencies

T001, then T002 to T004, then T005 and T006. MG-4716 and MG-4776 join first.

**In parallel**: nothing; T002 and T003 change the same file.

## Strategy

One story, one change.
