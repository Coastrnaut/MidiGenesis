# Tasks: A changed consent text asks again (MG-4374)

**Input**: Design documents from `specs/4374-mg-4374-changed-consent-text-asks-again/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/consent-counts.md

**Tests**: the ledger row asks for a planted fault, so tests come first and are seen to fail on the old code.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [ ] T001 Name MG-4374 in the headers of the two test files, tests/gui/test_cli_send_preview.cpp and tests/qt/test_claude_cli_studio_route.cpp

## Phase 2: Foundational

- [ ] T002 A helper of the tests that changes or removes `wording_sha256` in a saved `cli-route.json`, tests/gui/test_cli_send_preview.cpp

## Phase 3: User Story 1 - A new text needs a new yes (P1)

**Goal**: an old yes no longer covers a changed text.

**Independent Test**: the send window over a settings file whose fingerprint belongs to another text.

- [ ] T003 [US1] Test in the send window: fingerprint of another text, damaged and missing: **Send** asks with today's text; refusal gives `consent.required`, no start, entry unchanged, asks again; a yes sends and the next window does not ask; seen to fail on the old code, tests/gui/test_cli_send_preview.cpp
- [ ] T004 [US1] The fingerprint helper and the rule in `hasConsent`; `recordConsent` uses the helper; the consent text keeps every byte (FR-008), src/qt/cli_studio_route.cpp
- [ ] T005 [US1] The comment of `hasConsent` names the text, include/midigenesis/qt/cli_studio_route.h

## Phase 4: User Story 2 - The same text does not ask again (P1)

**Goal**: no question without a reason.

**Independent Test**: allow, load the settings file again, **Send**.

- [ ] T006 [US2] Test: after a yes and a reload the window does not ask; the same version number in another spelling does not ask, tests/gui/test_cli_send_preview.cpp

## Phase 5: User Story 3 - No way around the question (P1)

**Goal**: the send without the window follows the same rule.

**Independent Test**: `send()` with an entry for another text.

- [ ] T007 [US3] Test: `send()` is refused with `consent.required` and the stand-in never ran, for another and for a missing fingerprint; an entry of a second song stays valid, tests/qt/test_claude_cli_studio_route.cpp
- [ ] T008 [US3] `facts` gives the guard an entry only when its text fits, src/qt/cli_studio_route.cpp

## Phase 6: Polish

- [ ] T009 [P] **Your consent** says that a changed text asks again, docs/guides/privacy-security.md
- [ ] T013 [P] The guide says what the song itself holds of an answer (FR-012), docs/guides/privacy-security.md
- [ ] T010 [P] The other stored consents are read and listed (FR-010), specs/4374-mg-4374-changed-consent-text-asks-again/research.md
- [ ] T011 Planted fault `planted-4374-no-comparison.patch` (the text is not compared): exactly the rows of T003 and T007 fail, src/qt/cli_studio_route.cpp
- [ ] T012 The tests of the changed areas and of lists, guides and rules pass with current programs, tests/qt/CMakeLists.txt

## Dependencies & Execution Order

T001 and T002, then the tests T003, T006 and T007, then the code T004, T005 and T008. T009 and T010 at any time. T011 and T012 last.

## Parallel Example

T007 (tests/qt) and T003 with T006 (tests/gui) are in different files. T009 needs no code.

## Implementation Strategy

User story 1 alone closes the gap for a person. Stories 2 and 3 keep it from asking too often and from being passed by.

## Phase 7: Convergence

- [ ] T014 Test that after a consent refusal in the send window the outcome line in `outcomes.jsonl` and the send's entry in a draft name `consent.required` and hold no text, through `CliRouteVerbTransport` (src/gui/cli_verb_transport.cpp:88-91, :151-169), per FR-004 (partial)
