# Tasks: The consent for the Claude API names the account and ends with it (MG-4337)

**Input**: Design documents from `specs/4337-mg-4337-api-consent-names-the-account/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/account-in-consent.md; MG-4365 and MG-4353 built

**Tests**: written first. The window test uses the settings page, the Models panel and the Provider studio as a person does, with made-up keys.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [ ] T001 Reproduce on the version before this change, seen red: yes, **Replace key**, send: the second key is used without a question, tests/gui/test_mg4337_account_consent.cpp
- [ ] T002 Register the named tests `backlog.mg_4337.*`, tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 Test of the rule: same name and key; other key; other name; one field missing; none and a key; none and no key; two consents for one account have different salts and sums (FR-003, FR-004, FR-008), tests/ai/budget/api_verb_route_check.cpp
- [ ] T004 The account of a send as a function given to the route; the two fields as in data-model.md: `account_salt` "32 hex characters, random, new with every yes", `account_sha256` "SHA-256 over salt, account name and key, each with its length before it", include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp

## Phase 3: User Story 1 - Another account asks again (P1)

**Goal**: no other account pays without a yes.

**Independent Test**: five ways to change the account, then a send.

- [ ] T005 [US1] Test `another_account_asks`: after each of the five ways of SC-001 the question comes; before the answer the provider was not called; a no sends nothing and leaves the first yes (FR-003, SC-001), tests/gui/test_mg4337_account_consent.cpp
- [ ] T006 [US1] Test `compared_key_is_the_sent_key`: the account changes while the question is open, and between check and send: `route.api.account_changed`, no call, no call record, no reservation (FR-005), tests/gui/test_mg4337_account_consent.cpp, tests/ai/budget/api_verb_route_check.cpp
- [ ] T007 [US1] The chosen account's name and key as one reading; the verbs chain gets its key only from the send's account, src/gui/panels.h, src/gui/panels.cpp, src/gui/ai_connection.cpp
- [ ] T008 [US1] The check in the route and the new answer, src/ai/api_verb_route.cpp

## Phase 4: User Story 2 - The question says who pays (P1)

**Goal**: the name the person knows.

**Independent Test**: read the open question.

- [ ] T009 [US2] Test `question_names_the_account`: the address from the key file; "Windows Credential Manager key"; "studio" for a stand-in; the rest is letter for letter that of today (FR-001, FR-002, SC-002, SC-005), tests/gui/test_mg4337_account_consent.cpp
- [ ] T010 [US2] Test `no_key_and_no_name_stored`: all files of the data folder, the song, the messages and the log after the tests: no key, no part of one, no account name (FR-006, FR-007, SC-004), tests/gui/test_mg4337_account_consent.cpp
- [ ] T011 [US2] The name in the question only, src/ai/api_verb_route.cpp, src/gui/ai_connection.cpp

## Phase 5: User Story 3 - The same account is not asked twice (P2)

**Goal**: no needless question.

**Independent Test**: three sends and a restart; there and back.

- [ ] T012 [US3] Test `same_account_not_asked`: three sends, one restart, a switch to the second account and back: no question; cost limit and counts go on (FR-004, FR-009, SC-003), tests/gui/test_mg4337_account_consent.cpp

## Phase 5b: User Story 4 - "Always allow" is for one account (P1, default until the owner answers)

**Goal**: the general consent for the Claude API names the account and ends with it.

**Independent Test**: "Always allow", five ways to change the account, compose.

**Default until the owner answers (the lead, 2026-12-23). When the owner says no, T016 to T021 fall away.**

**2026-12-31: not built. T016 to T021 wait for the owner's yes to the added line (spec, session 2026-12-31).**

- [ ] T016 [US4] Test `always_allow_ends_with_the_account`: "Always allow" and "this session", each of the five ways of SC-001, then composing and the connection check: the question comes and names the account in use, no call before it; a no leaves the first yes; back on the first account, also after a restart, no question; a grant of an older version asks once more (FR-012, FR-013, SC-006), tests/gui/test_mg4337_account_consent.cpp
- [ ] T017 [US4] Test `no_change_to_an_account_without_consent`: the first key is rejected: with a consent for the second account it goes on as today, without one no call with the second key and `consent.account_required` (FR-014, SC-007), tests/gui/test_mg4337_account_consent.cpp
- [ ] T018 [US4] Test `other_providers_as_before`: question and stored grant of a server on this computer and of another server are the same bytes; the Claude question differs only by its one line; no key and no name in `consent-store.json`; a reader without an account gets no Claude consent (FR-006, FR-012, FR-013, FR-015, SC-008), tests/qt/test_consent.cpp
- [ ] T019 [US4] The two fields in the grant, one grant for each account, include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp
- [ ] T020 [US4] The line in the question, the check for both choices, the connected account, include/midigenesis/qt/consent.h, src/qt/consent.cpp, src/qt/claude_connect_service.cpp, src/gui/panels.cpp
- [ ] T021 [US4] The next account after a rejected key only with a consent, src/ai/keys/keyfile.cpp, src/gui/provider_studio.cpp, src/gui/mainwindow.cpp

## Phase 6: Polish

- [ ] T013 [P] The guide: the question names the account and comes again after a change; the sentence about "studio" goes; what "Always allow" covers (FR-010, FR-012), docs/guides/privacy-security.md
- [ ] T014 The eight planted faults of quickstart.md: each turns exactly its test red, quickstart.md
- [ ] T015 The tests of the changed areas pass with current programs; made-up keys only, no provider contacted (FR-011), tests/gui/test_mg4337_account_consent.cpp

## Dependencies & Execution Order

T001 to T004; T005 and T006 before T007 and T008; T009 and T010 before T011; T012 after T008; T016 to T018 before T019 to T021, after T004 and T007;
then T013 to T015.

## Parallel Example

T013 beside T012.

## Implementation Strategy

User stories 1 and 2 belong together: a question that comes again without a name would only confuse.
