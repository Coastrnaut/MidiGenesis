# Tasks: A stored Claude key is never lost silently

**Input**: Design documents from `specs/4683-mg-4683-keys-never-lost/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/key-store.md, quickstart.md; MG-4756 merged

**Tests**: requested. Every test uses a key store in memory and records in its own folder; T019 alone writes entries of its own below
`MidiGenesis/test/real-store/` in the Windows Credential Manager, and only the gate and CI run it.

## Phase 1: Setup

- [x] T001 Declare `KeyVault::stored`, `StoredCredential` ("made only for keys this call stored; wiped after use"), `AddedKey` ("alreadyStored: the store held exactly this key before"), `askStore` and `storeNewCredential` in include/midigenesis/ai/key_ring.h

## Phase 2: Foundational

- [x] T002 (`closeout/converge-4683.md` "Tasks and boxes", outside reader at 2294b190e9: `holds` in all three stores with its case `onlyNotFoundMeansNothingIsStored` in tests/qt/key_custody_recovery_check.cpp, re-read at 2294b190e9; backlog.cap_0014.ac01_keyring_unavailable_no_canary Passed in gate 14, MG-1807 run 20261228T230637Z) [P] Add `CredentialStore::holds` for the Windows, Secret Service and Keychain stores in include/midigenesis/qt/credentials.h, src/qt/credentials.cpp, src/qt/credentials_secret_service.cpp and src/qt/credentials_keychain.cpp: true, false for "not found", a fault for anything else; test in tests/qt/key_custody_recovery_check.cpp
- [x] T003 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: `stored` answered in key_ring_vault.cpp and studio_host.cpp; backlog.mg_4683.store and .commands green in gate 14, MG-1807 run 20261228T230637Z) Answer `stored` in src/qt/key_ring_vault.cpp and in the three vaults of src/cli_ws/studio_host.cpp
- [x] T004 [P] Map `keyring.store_unreadable` and `keyring.store_busy` to the input/output exit code in src/cli/studio/studio_core.cpp
- [x] T005 [P] Let the vault double of tests/support/key_ring_writer.h refuse to answer, and report a fault although it stored or deleted

## Phase 3: User Story 1 - Adding a key never replaces another (P1)

**Goal**: the store is asked first, and only an empty label is written

**Independent test**: `backlog.mg_4683.store`, `.race` and `.commands`

- [x] T006 [P] [US1] Write the `store` and `race` parts of tests/ai/multikey/key_store_check.cpp: another key, the same key (with spaces), a damaged value, a store that cannot answer, a busy store lock, two programs with two records and one label 20 times
- [x] T007 [P] [US1] Write the part for a lost record in tests/cli/studio/keys/keys_race_check.cpp: add, dry run and import against stored keys, and no key text in any output
- [x] T008 [US1] Implement `askStore`, `storeNewCredential` and `addKeyToRing` in src/ai/keys/key_ring.cpp
- [x] T009 [US1] Use them in `keys add` and `keys import` of src/cli/studio/studio_keys.cpp, with the notice of owner text 4
- [x] T010 [US1] Show the refusal and the notice in src/gui/keys_panel.cpp, and add both cases to tests/cli/studio/keys/test_keys_panel.cpp

## Phase 4: User Story 2 - Undoing takes back only its own key (P1)

**Goal**: an undo deletes only a value this call stored

**Independent test**: the undo cases of `backlog.mg_4683.store` and `.commands`

- [x] T011 [P] [US2] Add undo cases to tests/ai/multikey/key_store_check.cpp and tests/cli/studio/keys/keys_race_check.cpp: a key stored before, a key changed by another program, a store that reports a fault although it stored, a third key refused
- [x] T012 [US2] Compare before deleting in `takeBackCredentials` in src/ai/keys/key_ring.cpp and pass it label and key from src/cli/studio/studio_keys.cpp

## Phase 5: User Story 3 - Removing never loses the key without its entry (P1)

**Goal**: the answer of the store decides whether a key is gone

**Independent test**: the `remove` part of tests/ai/multikey/key_store_check.cpp

- [x] T013 [P] [US3] Write the `remove` part of tests/ai/multikey/key_store_check.cpp: a fault although deleted, "nothing deleted" from a store that cannot answer, a damaged value under a removed entry
- [x] T014 [US3] Ask `stored` after a deletion that did not say "deleted" in src/ai/keys/key_ring.cpp, and for the leftover notice in src/cli/studio/studio_keys.cpp and src/gui/keys_panel.cpp

## Phase 6: Polish

- [x] T015 Register `backlog.mg_4683.store|remove|race` in tests/ai/multikey/multikey.cmake and `backlog.mg_4683.commands` in tests/cli/studio/keys/keys.cmake
- [x] T016 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; every name of quickstart.md's regex green in gate 14, MG-1807 run 20261228T230637Z: backlog.mg_4683.*, backlog.mg_4756.*, gui.r6_keys_panel, core.r6_multikey_*, backlog.cap_0014.ac01_*) Build the touched targets and run the tests of quickstart.md
- [ ] T017 Plant today's behaviour and record that each plant turns its test red: replace a stored key, undo by label, ignore a store that cannot answer, no store lock, no question after a deletion, import by the record only
- [x] T018 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: as MG-4855 T015, join b18e9a1e14 before lists commit e0f9d1cc16; list checks green in gate 14, MG-1807 run 20261228T230637Z) Renew the generated lists in a separate last commit
- [x] T019 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; real.windows_credential_store and real.windows_credential_store_clean passed, not skipped, in gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d) Test the Windows stores' own answer below `MidiGenesis/test/real-store/`, never below the person's prefix, and remove the entries at the end: `real.windows_credential_store` in tests/qt/real_store/windows_real_store_check.cpp (MG-4831, amendments/001.md): nothing, a key, a damaged value, another key refused, a lost record. Run by the gate and CI only, not by agents; done when a gate log shows that it passed and was not skipped

## Phase 7: Repairs after the outside reading (2026-12-25)

- [x] T020 [US2] Build the texts of a failed add or import from the store's answer per label (`stillStoredText`, `stillListedText`) in src/ai/keys/key_ring.cpp and src/cli/studio/studio_keys.cpp; cases in tests/ai/multikey/key_store_check.cpp
- [x] T021 [US1] Refuse a label that differs only in upper and lower case, pass over it in an import, and let the test store ignore case (src/ai/keys/key_ring.cpp, src/cli/studio/studio_keys.cpp, tests/support/key_ring_writer.h)
- [x] T022 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: key_mark in key_ring.cpp, holdsMarked in key_ring_vault.cpp and studio_host.cpp; backlog.mg_4683.remove and .race green in gate 14, MG-1807 run 20261228T230637Z) [US3] Put `key_mark` into the entry, compare before deleting, and take the store's lock for a removal, in src/ai/keys/key_ring.cpp; `holdsMarked` in src/qt/key_ring_vault.cpp and the three vaults of src/cli_ws/studio_host.cpp
- [x] T023 [US3] Say what happened to the stored key after a removal, and what the store could not say, in src/cli/studio/studio_keys.cpp and src/gui/keys_panel.cpp; cases in tests/cli/studio/keys/keys_race_check.cpp and test_keys_panel.cpp
- [x] T025 [US3] Ask before an entry without a check value is removed: `removalQuestion` in src/ai/keys/key_ring.cpp, `--confirm-delete` in src/cli/studio/studio_keys.cpp, the question in src/gui/keys_panel.cpp; cases in tests/cli/studio/keys/keys_race_check.cpp and test_keys_panel.cpp
- [x] T026 [US3] Say what happened to the stored key also when the disk did not confirm the record of a removal, in `removeKey` in src/ai/keys/key_ring.cpp, which the command and the panel both show; one case each in tests/ai/multikey/key_store_check.cpp, tests/cli/studio/keys/keys_race_check.cpp and tests/cli/studio/keys/test_keys_panel.cpp (FR-009)
- [x] T027 [US3] Decide on the record under the lock whether to ask, in `removeKey` in src/ai/keys/key_ring.cpp, and let the command and the panel ask on its refusal; one case each in key_store_check.cpp, keys_race_check.cpp and test_keys_panel.cpp (FR-009, story 3 scenario 14)
- [x] T028 [US3] Ask before every removal in `removeSelected` of src/gui/keys_panel.cpp, with the key's label and "Keep the key" as the default (FR-009, story 3 scenario 15)
- [x] T029 [US3] Test it with the real question window and invented keys, `deleteAsksAndEnterKeepsTheKey` in tests/cli/studio/keys/test_keys_panel.cpp: Delete and then Enter, Esc or closing the window keeps the key; Delete and "Remove the key" remove only that key (SC-006)
- [x] T030 (owner's yes: decision 480, 2026-12-28 19:14 EST, "Yes, all of them", C1 in the proposed version, `closeout/owner-answers-gate-14.txt`; built words read by the outside reader in `closeout/converge-g14-second.md` at b43139e048, C1: "yes in the window. The command line starts with a small letter and has no full stop, because "; nothing was changed. To do it, add --confirm-delete" follows", verdict yes) [US3] Get the owner's yes for the final question on the branch `feat/mg-4683-wording` (src/gui/keys_panel.cpp, owner text 15)
- [x] T031 [US1] End the label search of an import after 64 labels with `keyring.no_free_label` in src/cli/studio/studio_keys.cpp; a store with a key under every name in tests/cli/studio/keys/keys_race_check.cpp (FR-003, owner text 16)
- [ ] T024 Plant each of these faults and record its red test: advice without asking the store, exact comparison of labels, deletion without comparison, deletion while "K1" is live, a silent list, a removal not confirmed by the disk that says nothing about the key, the question decided on an earlier read, a panel that removes at once

## Dependencies

T001 → T002, T003, T008. T006, T007, T011 and T013 can be written once T001 is done. T008 → T009, T010, T012. T014 is independent of T008.
T020 to T029 come before T016. T028 comes before T029; T030 needs no build of this branch. T015 to T018 come last, in order. T019 is written with T003 and ticked from the gate log.

## Parallel examples

T002 and T004; T006 and T007 (different files).

## Implementation strategy

Phases 1 to 4 belong together: a store that is asked but undone by label would still lose keys. Phase 5 can follow by itself.
