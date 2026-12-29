# Tasks: No program silently undoes another's change to the key ring

**Input**: Design documents from `specs/4756-mg-4756-key-ring-lock/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/key-ring-update.md, quickstart.md

**Tests**: requested. Every test uses a pretend vault and a record in its own temporary folder; no real credential store.

## Phase 1: Setup

- [x] T001 Declare `KeyRingChange`, `kKeyRingLockWait` (5 s), `KeyRingUpdateOptions`, `updateKeyRingLedger`, `addKeyToRing`, `KeyRingStore` and `keyRingStore` in include/midigenesis/ai/key_ring.h

## Phase 2: Foundational

- [x] T002 Implement `updateKeyRingLedger` in src/ai/keys/key_ring.cpp in the order of plan.md: thread flag, lock, fresh read, apply, guard, save, credential, put back
- [x] T003 Implement the guard of data-model.md in src/ai/keys/key_ring.cpp: spent "same or higher", reserved "lower only when `settles`", removed "false to true only", labels "never gone", rollover log "same or longer"
- [x] T004 [P] Map `keyring.ledger_busy` to the input/output exit code in src/cli/studio/studio_core.cpp

## Phase 3: User Story 1 - Two programs change the key ring and both changes stay (P1)

**Goal**: every command keeps what another program saved meanwhile

**Independent test**: `backlog.mg_4756.commands` and `backlog.mg_4756.processes`

- [x] T005 [P] [US1] Write tests/cli/studio/keys/keys_race_check.cpp: during the key input of `keys add` another command adds a key, lowers a cap, records terms, removes a key; each of the five commands against a writer that holds the lock
- [x] T006 [P] [US1] Write the `update` and `processes` parts of tests/ai/multikey/key_ring_update_check.cpp: three processes with 20 changes each on one record; a holder that is killed inside its change
- [x] T007 [US1] Implement `addKeyToRing` in src/ai/keys/key_ring.cpp
- [x] T008 [US1] Move `keys add`, `caps`, `terms`, `remove` and `import` to the shared update in src/cli/studio/studio_keys.cpp
- [x] T009 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: parity-map.json lines 565-625 match studio_keys.cpp; governance.r6_cli_parity, governance.r6_cli_parity_planted and cli.r6_parity_execute green in gate 14, MG-1807 run 20261228T230637Z) [US1] Name the new calls per command in tests/cli/studio/parity/parity-map.json

## Phase 4: User Story 2 - Recorded spend never goes down (P1)

**Goal**: a paid session works on the fresh record

**Independent test**: `backlog.mg_4756.session`

- [x] T010 [P] [US2] Write the `session` part of tests/ai/multikey/key_ring_update_check.cpp: two sessions booking on one key, a cap lowered and a key removed under an open session, a busy lock while booking, a stale copy refused
- [x] T011 [US2] Run every `KeyRingSession` change through `KeyRingStore`, or under the lock of the file it follows, in src/ai/keys/key_ring.cpp, with the decision of `preflight` on the fresh record
- [x] T012 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: followFile in real_validation.cpp, otherProgram in fsa_route.cpp; fullsong.fsa_other_program, test_real_validation_budget and test_real_validation_spend_records green in gate 14, MG-1807 run 20261228T230637Z) [US2] Let the paid session of tests/tools/real_validation.cpp follow the file (MG-5239), keeping its record-failure note; the slot `otherProgram` of tests/qt/fs/fsa_route.cpp (`fullsong.fsa_other_program`) lowers a cap during a mock run

## Phase 5: User Story 3 - A refused change is said and leaves the two halves together (P1)

**Goal**: credential and entry stay together, or the person is told

**Independent test**: the refusal cases of `backlog.mg_4756.update` and `backlog.mg_4756.commands`

- [x] T013 [P] [US3] Add refusal cases to tests/cli/studio/keys/keys_race_check.cpp and tests/ai/multikey/key_ring_update_check.cpp: label taken, key removed, record not writable, take back failing, a deletion refused, a program that ends between record and credential, lock busy, record replaced but not confirmed for an add, a reservation and a cost (FR-007, by the save fault switch), and the bytes and texts of FR-010
- [x] T014 (`closeout/converge-g14-second.md`, outside reader at b43139e048, B1: "yes. The amount is named only when it was really reserved. "is booked" is said only for a change that is in place but not confirmed", verdict yes; C4 and C5 unchanged, owner decision 480 "Yes, all of them"; B1 in its proposed version per decision 478) [US3] Implement the texts of the spec's "Owner texts" 1 to 7 in src/ai/keys/key_ring.cpp and src/cli/studio/studio_keys.cpp

## Phase 6: User Story 4 - The Keys panel shows what is there now (P2)

**Goal**: panel actions use the shared update and the table is fresh after each

**Independent test**: `gui.r6_keys_panel`

- [x] T015 [P] [US4] Add to tests/cli/studio/keys/test_keys_panel.cpp: add, remove and set cap against another writer; a refused cap for a key removed elsewhere; the table after each
- [x] T016 [US4] Move the three actions to the shared update and refresh after refusals in src/gui/keys_panel.cpp

## Phase 7: Polish

- [x] T017 Register the tests in tests/ai/multikey/multikey.cmake and tests/cli/studio/keys/keys.cmake
- [x] T018 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861; every name of quickstart.md's regex green in gate 14, MG-1807 run 20261228T230637Z: backlog.mg_4756.*, core.r6_multikey_*, governance.r6_multikey_redaction, gui.r6_keys_panel, backlog.mg_4060.us1_key_commands, fullsong.fsa_other_program) Build the touched targets and run the tests of quickstart.md, with the existing key-ring and real-validation ring tests that use no real store
- [ ] T019 Plant the old way of saving per writer (add, caps, terms, remove, import, three panel actions, session, real-validation tool), no lock, no take back, no guard; record that each plant turns its test red
- [x] T020 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: lists commit e0f9d1cc16 after the MG-4756 join 9179192d1a, later commits touch only tests; governance.generated_staleness_labels, interface_index and test_audit_selftest green in gate 14, MG-1807 run 20261228T230637Z) Renew the generated lists in a separate last commit

## Dependencies

T001 → T002, T003 → T007, T008, T011, T016. T005, T006, T010, T013, T015 can be written once T001 is done. T012 needs T011.
T017 to T020 come last, in order.

## Parallel examples

T005 and T006; T010 and T015 (different files). T004 beside T002.

## Implementation strategy

The first useful part is Phase 1 to 3 (the commands). The session (Phase 4) closes the longest gap and joins in the same part, because
one unprotected writer undoes the protection of the others.
