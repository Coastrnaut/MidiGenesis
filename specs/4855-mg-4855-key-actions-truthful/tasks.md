# Tasks: Key actions tell the truth when saving or reading fails

**Input**: Design documents from `specs/4855-mg-4855-key-actions-truthful/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/key-texts.md

A box is ticked only when the thing is built and its test has passed.

## Phase 1: Setup

- [ ] T001 Work on a base with MG-4683 and MG-4831 in the branch `feat/mg-4855-key-actions-truthful`

## Phase 2: Foundational

- [x] T002 Let `rollback` return a status in `include/midigenesis/ai/claude_connect.h`, and change its implementers in `src/gui/ai_connection.cpp` and `tests/gui/test_connect_claude_dialog.cpp` (FR-003)

## Phase 3: User Story 1 - A failed connection never loses a key silently (P1)

**Goal**: the message names what could not be put back. **Independent test**: `test_claude_connect`.

- [x] T003 [US1] Check the withdrawal, the settings and the key in `rollback`, and name each, in `src/qt/claude_connect_service.cpp` (FR-003)
- [x] T004 [US1] Build the message from that result, without "Nothing was changed", in `src/ai/provider/claude_connect.cpp` (FR-003, FR-006)
- [x] T005 [US1] Fail when the permission wasn't saved in `src/qt/claude_connect_service.cpp` (FR-002)
- [x] T006 [US1] Test the write back, the delete, the permission (both ways), the settings and the good case in `tests/qt/test_claude_connect.cpp`
- [x] T016 [US1] Undo a key also when storing it was reported as failed, and judge by what the store holds afterwards, in `src/qt/claude_connect_service.cpp`; test it in `tests/qt/test_claude_connect.cpp` (FR-003, story 1 scenarios 6 and 7) (test_claude_connect passed again after the last code change: mg-4962-g13/key-test.log and key-cases.log at 3ecb35dab8)
- [x] T017 [US1] Withdraw a permission also when saving it was reported as failed, only this one, and put back a permission for this session, in `src/qt/consent.cpp`, `src/workspace/consent_store.cpp` and `src/qt/claude_connect_service.cpp`; test it in `tests/qt/test_claude_connect.cpp` and `tests/qt/test_consent.cpp` (FR-003, edge cases) (both passed again after the last code change: mg-4962-g13/key-test.log and key-cases.log at 3ecb35dab8)

## Phase 4: User Story 2 - A key store that can't be read loses no key (P1)

**Goal**: 0 writes and 0 deletes. **Independent test**: `test_claude_connect`.

- [x] T007 [US2] Ask the store before anything is stored in `src/qt/claude_connect_service.cpp` (FR-001)
- [ ] T008 [US2] Test both refusals in `tests/qt/test_claude_connect.cpp`, and that a locked keyring sees no write in `tests/qt/key_custody_recovery_check.cpp`

## Phase 5: User Story 3 - "No key" is said only when there is none (P2)

**Goal**: four places say that the store can't be read. **Independent test**: `test_ai_account` and `backlog.mg_4060.us2_stored_value_named`.

- [ ] T009 [US3] Separate "can't be read" from "nothing stored" in `readClaudeKey`, `include/midigenesis/qt/credentials.h` and `src/qt/credentials.cpp`; name the reason in `src/qt/credentials_secret_service.cpp` and `src/qt/credentials_keychain.cpp` (FR-004)
- [ ] T010 [US3] Add the state and the key test's answer in `include/midigenesis/qt/ai_account.h` and `src/qt/ai_account.cpp` (FR-005)
- [ ] T011 [US3] Show it in `src/gui/ai_settings_page.cpp`, `src/gui/panels.h`, `src/gui/panels.cpp` and `src/gui/ai_connection.cpp` (FR-004, FR-005)
- [ ] T012 [P] [US3] Test the state and the key test in `tests/qt/test_ai_account.cpp`
- [x] T013 [P] [US3] Test the four places in `tests/gui/claude_key_routes_check.cpp`

## Phase 6: Polish

- [ ] T014 Plant each repaired fault (patches outside the repository) and see the named test turn red (SC-005)
- [ ] T015 Renew the generated lists in a separate last commit, when a list names the tests or codes

## Dependencies

T002 comes before T003 and T004. T009 comes before T010 and T011. US1 and US2 share one file; US3 is independent of both. T014 needs a build.

## Parallel example

T012 and T013 touch different files.

## Implementation strategy

US2 and US1 first: they stop the loss of a key. US3 then stops the wrong advice.
