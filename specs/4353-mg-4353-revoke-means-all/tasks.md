# Tasks: Revoke withdraws every consent, and a new yes works again (MG-4353)

**Input**: Design documents from `specs/4353-mg-4353-revoke-means-all/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/revoke-messages.md; MG-4365 built (the stored withdrawal)

**Tests**: written first. The window tests press the buttons and answer the real questions as a person does, with scripted providers and the planted
Claude Code stand-in.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [ ] T001 Reproduce the three faults of research.md on the version before this change: one test per fault, seen red, tests/gui/test_mg4353_revoke.cpp
- [x] T002 Register the named tests `backlog.mg_4353.*`, tests/qt/CMakeLists.txt (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)

## Phase 2: Foundational

- [x] T003 Test: a listener removed during a notification is not called; a listener for "the withdrawal is over" is called once, after all others, tests/qt/test_consent.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T004 `revoke` and `revokeAll` give back their result (data-model.md), `notify` skips removed listeners, the new kind of listener, the revoked flag atomic, include/midigenesis/qt/consent.h, src/qt/consent.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)

## Phase 3: User Story 1 - Revoke all means all (P1)

**Goal**: one press, and no way sends on an old yes.

**Independent Test**: one consent of each kind, Revoke all, one send on each way.

- [x] T005 [US1] Test `revoke_all_means_all`: provider, AI verbs with the Claude API, Claude Code and an approved song batch, each allowed; after **Revoke all** each asks or refuses, also after a restart, and nothing was sent; the button works while Offline; the message names the kinds (FR-001, FR-003, SC-001), tests/gui/test_mg4353_revoke.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T006 [US1] Test `revoke_one_takes_what_builds_on_it`: **Revoke consent** also ends the AI verbs' consents with that model and leaves another model's; **Withdraw consent** ends Claude Code for songs and batches and leaves the Claude API (FR-002), tests/gui/test_mg4353_revoke.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T007 [US1] Test `running_requests_stop`: a running API request and a running stand-in of Claude Code are stopped and not started again; a whole answer that had arrived is shown and kept; a batch ends before its next song; the message says "may be charged" (FR-007), tests/gui/test_mg4353_revoke.cpp, tests/qt/test_claude_cli_studio_route.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T008 [US1] The buttons use the withdrawal of MG-4365 for exactly what FR-001 and FR-002 name, and clear the old entries of every kind, src/gui/provider_studio.cpp, src/gui/provider_studio.h, src/gui/cli_route_settings_panel.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T009 [US1] A withdrawal stops the running Claude Code program with its own reason, by the way Offline uses, include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp (met: outside reading converge-4365-g12.md)
- T010 ~~[US1] The message line with accessible name and announcement, the texts of "Until the owner's yes" in contracts/revoke-messages.md (FR-015); the line of a failed withdrawal stays, src/gui/provider_studio.cpp, src/gui/cli_route_settings_panel.cpp~~ Struck 2026-12-28: the owner said yes (decision 472), so the "Until the owner's yes" texts are no longer wanted; the program shows the approved texts (withdrawal_message.cpp) and T023 replaces this task (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861).

## Phase 4: User Story 2 - A withdrawal that was not stored is said (P1)

**Goal**: no silence, and no send in this window.

**Independent Test**: a plain file stands where the withdrawals are stored, and the store is locked; press each button; send.

- [x] T011 [US2] Test `not_stored_is_said`: three buttons, each with a place that cannot be written: the message has the cause and no path, key or account; the next send asks, and a no sends nothing; an approved song batch sends nothing either; a yes counts for its way only; with the cause gone, pressing again stores it (FR-004, FR-005, FR-006, SC-002), tests/gui/test_mg4353_revoke.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T012 [US2] Test `old_entry_stays_is_said`: only the consent file is protected: the withdrawal counts, also after a restart, and the message names the leftover (contracts/revoke-messages.md), tests/gui/test_mg4353_revoke.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T013 [US2] The results reach the message line, src/gui/provider_studio.cpp, src/gui/cli_route_settings_panel.cpp (met: outside reading converge-4365-g12.md)

## Phase 5: User Story 3 - A new yes works at once (P1)

**Goal**: send, revoke, yes, answer.

**Independent Test**: that sequence on each surface that keeps a connection.

- [x] T014 [US3] Test `new_yes_works`: AI verbs, **Compose with AI** and an AI action on a part: send, revoke, send, yes: the second answer arrives; with a no nothing is sent; a preview from before sends nothing; refused work does not start by itself (FR-008, FR-009, SC-003), tests/gui/test_mg4353_revoke.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T015 [US3] Test `counts_go_on`: a session limit of two requests: after send, revoke, yes, send the third is refused by the limit, and the shown counts are those of both (FR-010, SC-004), tests/gui/test_mg4353_revoke.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T016 [US3] Test `open_batch_stays_reachable`: an open batch, revoke, **Get the batch results** and **Stop the batch**: each asks first; a yes brings the answers, a no contacts nothing and the batch stays listed (FR-014, SC-005), tests/gui/test_mg4353_revoke.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T017 [US3] After a withdrawal the connection drops both kept chains and the verbs session; the new chain books into the same count of the window (MG-4735), src/gui/ai_connection.cpp, src/gui/ai_connection.h (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T018 [US3] The two batch buttons ask first, src/gui/provider_studio.cpp (met: outside reading converge-4365-g12.md)

## Phase 6: Polish

- [x] T019 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: the approved A7 sentences in ai-composer.md:159 and privacy-security.md:261 and :342, checked by exact text; owner decision 476) [P] The guides: what Revoke all covers, when it could not be stored, a new yes works at once, a running Claude Code request is stopped (FR-012), docs/guides/privacy-security.md, docs/guides/ai-composer.md
- [x] T020 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: window inventory renewed in e0f9d1cc16; test_consent_dialog, ux.usability_baseline and ux.usability_baseline_negative green in gate 14, MG-1807 run 20261228T230637Z) The window's lists for the new line and texts are renewed; no consent question changed a word: `test_consent_dialog` and the wording tests pass unchanged (FR-011, SC-006), src/gui/provider_studio.cpp
- [ ] T021 The five planted faults of quickstart.md: each turns exactly its test red, quickstart.md
- [x] T022 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; test_mg4353_revoke, all 10 backlog.mg_4353.*, the governance and docs checks and the product guards green in gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d) The tests of the changed areas and of lists, guides and rules pass with current programs; no test contacts a provider or starts Claude Code (FR-013), tests/gui/test_mg4353_revoke.cpp

- [x] T024 [US1] Session 2026-12-28: `manyOldEntries`: 273 old entries of the shared store, mock and replay only, and a damaged file: one press of **Revoke all** takes everything back at once and says so in one sentence; it never says "There was no consent to take back." while mock or replay consents stood there (FR-001, FR-003), src/qt/consent.cpp, tests/gui/test_mg4353_revoke.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T025 [US2] Session 2026-12-28, after the outside reading of MG-4365 (S1, W1): `heldFileDelaysNothing`: another program has consent-store.json in use: after **Revoke all** and **Revoke consent** the withdrawal is in force and the running request is stopped within 2 seconds, also when the stored consents can't be read; the old entries go or are named; the message about a withdrawal that was not stored names the restart (FR-004, FR-007), src/qt/consent.cpp, src/gui/mainwindow.cpp, src/gui/withdrawal_message.cpp, tests/gui/test_mg4353_revoke.cpp (seen red at 12d22c06f1 in 5256-s1red-test.log; green in the logs of 2026-12-28 at ee55d715a2: 5256-s1green-test.log and 5256-s1product-test.log)
- [x] T023 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: the A7 messages in the program, one hit each, and in the guides; owner decisions 472 and 476; test_mg4353_revoke green in gate 14, MG-1807 run 20261228T230637Z) After the owner's yes: the messages of contracts/revoke-messages.md and the guide passages (FR-003, FR-004, FR-007, FR-012, FR-014), from the commit that holds them, src/gui/withdrawal_message.cpp, docs/guides/privacy-security.md, docs/guides/ai-composer.md

## Dependencies & Execution Order

MG-4365 first. T001 to T004; then the stories in order, tests before code: T005 to T007 before T008 to T010; T011 and T012 before T013; T014 to T016
before T017 and T018; then T019 to T022. T023 waits for the owner. Until then the tests of T005, T007, T011 and T012 check the texts of "Until the
owner's yes"; the checks of the new messages come with T023, and T019 has no text to write before it.

## Parallel Example

T019 beside T017.

## Implementation Strategy

User story 3 can be delivered alone if MG-4365 is late: it needs only T003 and T004. Stories 1 and 2 need the stored withdrawal.

## How to go on (2026-12-27)

See "How to go on" in the tasks of MG-4365: both are one part.
