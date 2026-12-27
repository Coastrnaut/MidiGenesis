# Tasks: A refused brief session offers the plan of the open song

**Input**: Design documents from `specs/4045-mg-4045-brief-session-offers-open-plan/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/plan-offer.md

**Tests**: required (ledger criteria with a planted failure).

## Phase 1: Setup

- [x] T001 Check that MG-3947 is on this branch and `lockedSongRefusesTheStart` in `tests/gui/test_composer_session.cpp` passes

## Phase 2: Foundational

- [X] T002 The offer in `ComposerSessionService` (`src/gui/composer_session.h`, `src/gui/composer_session.cpp`): title ("untitled" without one, at most 40 characters and then "..."), text, song; made only by the rule of research D2

## Phase 3: User Story 1 - The refusal shows the way on (Priority: P1)

**Goal**: name and button. **Independent test**: refused brief, then the button.

- [X] T003 [US1] Test `refusedBriefOffersTheOpenPlan` in `tests/gui/test_composer_session.cpp`, classic song and song folder: text with the lock and the title, button shown; 0 requests, 0 questions, no new session, listed session, song and plan text as before; then the button: one question, session over the plan, lock kept; keyboard and spoken name; a long title and one with "&"
- [X] T004 [US1] The text of the refusal and `startOfferedPlan` in `src/gui/composer_session.cpp` (FR-001, FR-002, FR-003)
- [X] T005 [US1] The button `sessionStartOfferedPlan` on the page in `src/gui/composer_session.cpp` (FR-006)

## Phase 4: User Story 2 - No promise without a plan (Priority: P1)

**Goal**: the plain refusal, and an offer that ends. **Independent test**: four cases without a plan.

- [X] T006 [US2] Test `noOfferWithoutThePlanOfTheSong` in `tests/gui/test_composer_session.cpp`: empty, no plan text, plan of another song that fits a chord lock, plan that the lock refuses, a track added by hand, region locks that cannot be read; text word for word that of MG-3947, no button (FR-004)
- [X] T007 [US2] Test `offerEndsWithTheSong` in `tests/gui/test_composer_session.cpp`: song edited, another song, a session started, plan text changed; an edit that the lock refuses does not end it; the message never names a button that is gone (FR-005)
- [X] T008 [US2] The end of the offer in `src/gui/composer_session.cpp`

## Phase 5: Polish

- [x] T009 Run the tests of quickstart.md; all pass
- [x] T010 Plant the faults of quickstart.md one by one, note which test fails, take each back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4045-results.md` (result: 2 of 2 tests of quickstart.md passed, planted faults caught: 4045a by refusedBriefOffersTheOpenPlan, offerEndsWithTheSong; 4045b by noOfferWithoutThePlanOfTheSong; 4045c by refusedBriefOffersTheOpenPlan, offerEndsWithTheSong; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4045-results.md)

## Dependencies

T002 before T004, T005 and T008. Nothing runs in parallel: one source file and one test file.

## Strategy

Story 1 with the rule of T002 is already safe; story 2 adds the end of the offer.
