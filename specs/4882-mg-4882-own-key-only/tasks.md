# Tasks: A paid run uses only its own ring's keys

**Input**: Design documents from `specs/4882-mg-4882-own-key-only/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/own-key.md

A box is ticked only when the thing is built and its test has passed.

## Phase 1: Setup

- [ ] T001 Work on a base with MG-4683 and MG-4831 in the branch `feat/mg-4882-own-key-only`

## Phase 2: Foundational

- [x] T002 Add the rule `ownKeyStored` with the code `keyring.other_key` and its message in `include/midigenesis/ai/key_ring.h` and `src/ai/keys/key_ring.cpp` (FR-001, FR-003, FR-006)

## Phase 3: User Story 1 - No one else's account pays (P1)

**Goal**: a request that another ring's key would pay is not sent. **Independent test**: `core.r6_multikey_own_key`.

- [x] T003 [US1] Give the ring session the key store (`setKeyStore`), ask the rule in `preflight` inside the locked change, and make it a policy refusal, in `src/ai/keys/key_ring.cpp` (FR-001, FR-002)
- [ ] T004 [P] [US1] Compare the key that is read for the send in `src/qt/key_ring_vault.cpp` (FR-004)
- [ ] T005 [US1] Use `setKeyStore` at the three places of the paid-run tool in `tests/tools/real_validation.cpp` (FR-001)
- [x] T006 [P] [US1] Test the key in use, the next key, an entry without a check value and a missing key in `tests/ai/multikey/multikey_check.cpp` and `tests/ai/multikey/multikey.cmake`
- [ ] T007 [P] [US1] Test a key replaced after the check in `tests/qt/test_credentials_multikey.cpp`

## Phase 4: User Story 2 - The check before a run says it too (P2)

**Goal**: the free check and the model list give the reason. **Independent test**: `test_real_validation_connect`.

- [ ] T008 [US2] Ask the rule in the free check and in the model list, in `tests/tools/real_validation.cpp` (FR-005)
- [ ] T009 [US2] Test the free check and the model list with another key and with the ring's own key in `tests/qt/test_real_validation_connect.cpp`

## Phase 5: Polish

- [ ] T010 Plant a fault for each of the four checks (patches outside the repository) and see the named test turn red (SC-004)
- [ ] T011 Renew the generated lists in a separate last commit, when a list names the tests or codes

## Dependencies

T002 comes first; T003 before T005; T008 after T005. US2 needs only T002. T010 needs a build.

## Parallel example

T004, T006 and T007 touch different files.

## Implementation strategy

US1 alone already protects the money; US2 tells the person earlier.
