# Tasks: A changed consent text asks again (MG-4374)

**Input**: Design documents from `specs/4374-mg-4374-changed-consent-text-asks-again/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/consent-counts.md

**Tests**: the ledger row asks for a planted fault, so tests come first and are seen to fail on the old code.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: test_cli_send_preview.cpp:5, test_claude_cli_studio_route.cpp:5) Name MG-4374 in the headers of the two test files, tests/gui/test_cli_send_preview.cpp and tests/qt/test_claude_cli_studio_route.cpp

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: test_cli_send_preview.cpp:63; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1795 Passed) A helper of the tests that changes or removes `wording_sha256` in a saved `cli-route.json`, tests/gui/test_cli_send_preview.cpp

## Phase 3: User Story 1 - A new text needs a new yes (P1)

**Goal**: an old yes no longer covers a changed text.

**Independent Test**: the send window over a settings file whose fingerprint belongs to another text.

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: test_cli_send_preview.cpp:231; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1795 Passed; no red run of it is recorded) Test in the send window: fingerprint of another text, damaged and missing: **Send** asks with today's text; refusal gives `consent.required`, no start, entry unchanged, asks again; a yes sends and the next window does not ask; seen to fail on the old code, tests/gui/test_cli_send_preview.cpp
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: cli_studio_route.cpp:833-838, 865; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1795 Passed) The fingerprint helper and the rule in `hasConsent`; `recordConsent` uses the helper; the consent text keeps every byte (FR-008), src/qt/cli_studio_route.cpp
- [x] T005 [US1] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: cli_studio_route.h:222-225) The comment of `hasConsent` names the text, include/midigenesis/qt/cli_studio_route.h

## Phase 4: User Story 2 - The same text does not ask again (P1)

**Goal**: no question without a reason.

**Independent Test**: allow, load the settings file again, **Send**.

- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: test_cli_send_preview.cpp:286; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1795 Passed) Test: after a yes and a reload the window does not ask; the same version number in another spelling does not ask, tests/gui/test_cli_send_preview.cpp

## Phase 5: User Story 3 - No way around the question (P1)

**Goal**: the send without the window follows the same rule.

**Independent Test**: `send()` with an entry for another text.

- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: test_claude_cli_studio_route.cpp:406-417; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1487 Passed) Test: `send()` is refused with `consent.required` and the stand-in never ran, for another and for a missing fingerprint; an entry of a second song stays valid, tests/qt/test_claude_cli_studio_route.cpp
- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: seen through T007's test; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1487 Passed; research noted it has no test of its own) `facts` gives the guard an entry only when its text fits, src/qt/cli_studio_route.cpp

## Phase 6: Polish

- [x] T009 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/guides/privacy-security.md:274-278) **Your consent** says that a changed text asks again, docs/guides/privacy-security.md
- [x] T013 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/guides/privacy-security.md:273 and :324) The guide says what the song itself holds of an answer (FR-012), docs/guides/privacy-security.md
- [x] T010 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: research.md:18-29) The other stored consents are read and listed (FR-010), specs/4374-mg-4374-changed-consent-text-asks-again/research.md
- [ ] T011 Planted fault `planted-4374-no-comparison.patch` (the text is not compared): exactly the rows of T003 and T007 fail, src/qt/cli_studio_route.cpp
- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1795, 1487 Passed) The tests of the changed areas and of lists, guides and rules pass with current programs, tests/qt/CMakeLists.txt

## Dependencies & Execution Order

T001 and T002, then the tests T003, T006 and T007, then the code T004, T005 and T008. T009 and T010 at any time. T011 and T012 last.

## Parallel Example

T007 (tests/qt) and T003 with T006 (tests/gui) are in different files. T009 needs no code.

## Implementation Strategy

User story 1 alone closes the gap for a person. Stories 2 and 3 keep it from asking too often and from being passed by.

## Phase 7: Convergence

- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: tests/gui/test_proof_d_cases.cpp:82, 343; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 2039 Passed) Test that after a consent refusal in the send window the outcome line in `outcomes.jsonl` and the send's entry in a draft name `consent.required` and hold no text, through `CliRouteVerbTransport` (src/gui/cli_verb_transport.cpp:88-91, :151-169), per FR-004 (partial)
