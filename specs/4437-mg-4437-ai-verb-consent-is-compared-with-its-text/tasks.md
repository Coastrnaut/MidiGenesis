# Tasks: A consent counts only for the text the person saw (MG-4437)

**Input**: Design documents from `specs/4437-mg-4437-ai-verb-consent-is-compared-with-its-text/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/consent.md

**Tests**: written first. The window test answers the real question box as a person does.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - A changed text asks again before the AI verbs send (P1)

**Goal**: the yes counts for the text that was shown.

**Independent Test**: allow it, replace the stored fingerprint, send again.

- [ ] T001 [US1] Test `aYesToAnotherTextAsksAgain`: the person presses Send and answers the question; a yes with another fingerprint and a yes without one ask again with today's text before anything is sent; a no stores and sends nothing; a yes to today's text asks no more, also with a new route (FR-001, FR-002, FR-004, FR-005), tests/gui/test_api_verb_route.cpp
- [ ] T002 [US1] Test: the stored field, another amount and another song name are no change, another text is; the check inside the send refuses (FR-001 to FR-004), tests/ai/budget/api_verb_route_check.cpp
- [ ] T003 [US1] The text of the question and its fingerprint in the route, stored and compared, include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp
- [ ] T004 [US1] The window shows the route's text, word for word as before (FR-009), src/gui/api_verb_transport.cpp
- [ ] T005 [P] [US1] The guide says that a changed text asks again also here (FR-010), docs/guides/privacy-security.md

## Phase 4: User Story 2 - A changed provider consent cannot slip through (P1)

**Goal**: a changed text without a raised number is noticed, and a raised number asks everybody.

**Independent Test**: change one word of each text; raise a number and read a yes without one.

- [ ] T006 [US2] Test `providerTextsKeepTheirNumbers`: the four full texts, each beside its number; the message says what to do (FR-006, SC-003), tests/gui/test_consent_dialog.cpp
- [ ] T007 [US2] Test: a yes without a number is read as number 1 and does not cover number 2; today's bytes stay (FR-007, FR-008), tests/core_standalone/mg2530_consent_rights_check.cpp; an imported yes too, `importedYesCountsForTheFirstText`, tests/gui/test_consent_dialog.cpp
- [ ] T008 [US2] A constant for the first number, used for reading, writing and the import, include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp, src/qt/consent.cpp

## Phase 5: Polish

- [ ] T009 Planted fault `planted-4437-text-not-compared.patch`: exactly T001 and T002 fail, src/ai/api_verb_route.cpp
- [ ] T010 Planted fault `planted-4437-provider-text-changed.patch`: exactly T006 fails, for each of the four texts, src/qt/consent.cpp, src/gui/connect_claude_dialog.cpp
- [ ] T011 Planted fault `planted-4437-old-yes-takes-the-new-number.patch`: exactly T007 and T006 fail, and `cli.r6_consent_single_store` and `test_provider_settings`, which expect number 1 for these texts, include/midigenesis/workspace/consent_store.h
- [ ] T012 The tests of the changed areas and of lists, guides and rules pass with current programs, tests/gui/test_api_verb_route.cpp

## Dependencies & Execution Order

T001 and T002, then T003 to T005; T006 and T007, then T008; then T009 to T012. The two stories do not depend on each other.

## Parallel Example

T005 beside T003.

## Implementation Strategy

User story 1 first; it is complete by itself.

## Phase 6: Convergence

- [ ] T013 Add a registered tier_gate docs test that fails when docs/guides/privacy-security.md no longer says that a changed text of the question asks again for the tab AI verbs with the Claude API per FR-010, SC-006 (missing)
