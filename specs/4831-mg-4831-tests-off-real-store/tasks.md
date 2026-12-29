# Tasks: Tests keep their made-up keys out of the computer's real key store

**Input**: Design documents from `specs/4831-mg-4831-tests-off-real-store/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/test-key-store.md

**Tests**: required (SC-006). No test and no planted fault may reach the person's keys. Only T010's program calls Windows, and only for
names below `MidiGenesis/test/real-store/`.

## Phase 1: Setup

- [x] T001 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, credentials.cpp 135-142, credentials_keychain.cpp 55, credentials_secret_service.cpp 42; core.credential_guard and test_mg4741_credential_guard Passed in gate 14, MG-1807 run 20261228T230637Z) Merge MG-4741's branch and let its guard answer MG-4683's question "is anything stored" in `src/ai/credential_guard.cpp`, `src/qt/credentials.cpp`, `src/qt/credentials_keychain.cpp` and `src/qt/credentials_secret_service.cpp`; cases in `tests/ai/credential_guard_check.cpp` and `tests/qt/test_mg4741_credential_guard.cpp` (FR-011)

## Phase 2: Foundational

- [x] T002 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, studio_host.cpp 544 and 595-640; cli.r6_studio_keys* Passed in gate 14, MG-1807 run 20261228T230637Z) Make the test key store of `src/cli_ws/studio_host.cpp` available on Windows, with file names of 32 hex characters of the SHA-256 of prefix and label (data-model.md, research R2)

## Phase 3: User Story 1 - The ten tests never touch the real key store (P1)

**Goal**: no call to the real store from the eleven tests.

**Independent Test**: they pass while `build.tests_off_real_store` finds no Windows call in them.

- [x] T003 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, all five files include mg4741_counting_stores.h; test_credentials, test_credentials_multikey, test_ai_account, test_provider_panel, governance.r6_multikey_redaction Passed in gate 14, MG-1807 run 20261228T230637Z) [P] [US1] Put the Windows store over the stand-in of `tests/support/mg4741_counting_stores.h` in `tests/qt/test_credentials.cpp`, `tests/qt/test_credentials_multikey.cpp`, `tests/qt/test_ai_account.cpp`, `tests/gui/test_provider_panel.cpp` and `tests/ai/multikey/multikey_redaction_check.cpp` (FR-001, research R1)
- [x] T004 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, real_validation.h 51-52 practiceCredentialStore; test_real_validation_connect Passed in gate 14, MG-1807 run 20261228T230637Z) [P] [US1] Give practice runs a store in memory in `tests/tools/real_validation.cpp` and `tests/tools/real_validation.h`, with the real store created in one place for paid runs only; use it in `tests/qt/test_real_validation_connect.cpp` (FR-005)
- [ ] T005 [US1] Read the test folder instead of Windows in `tests/cli/studio/keys/keys_cli_check.cpp`, the program of `cli.r6_studio_keys`, `cli.r6_studio_keys_redaction`, `cli.r6_studio_keys_import` and `backlog.mg_4535.ac02`; `cli.r6_studio_catalog_sufficiency` gets the same store (FR-001)
- [x] T006 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, the lock left only on the real-store test, serial_locks_b.cmake 22 and real_store.cmake 15; the two tests are not in windows_only.cmake; build.tests_off_real_store Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] Take the lock `windows-credential-store` off tests that no longer use the store, and correct their reasons, in `tests/qt/CMakeLists.txt`, `tests/ai/multikey/multikey.cmake`, `tests/windows_only.cmake` and `tests/governance/repo_structure/serial_locks_b.cmake`. `test_credentials_multikey` and `test_real_validation_connect` were Windows only because of the store and now run on Linux and macOS too

## Phase 4: User Story 2 - The test key store can never hold a real key (P1)

**Goal**: only made-up keys, only with all three settings.

**Independent Test**: a key without the mark is refused and no file holds it; each missing setting is refused.

- [x] T007 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, studio_host.cpp 208-213 and 595-640, the data-model.md table) [US2] Accept only keys that start with `sk-ant-test-` (`cred.test_keys_only`) and choose the store by the table of data-model.md in `src/cli_ws/studio_host.cpp`; the person's branch stays as it is (FR-002, FR-003, FR-004, FR-007, FR-012)
- [x] T008 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, keys_cli_check.cpp scenario 12, 416-455; cli.r6_studio_keys Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Add the cases to `tests/cli/studio/keys/keys_cli_check.cpp`: a key without the mark by add and by import, with no file, record or output holding it; no test-run mark; no test record; the real-store setting beside a test record still gives the test folder (SC-003)

## Phase 5: User Story 3 - One small test of the real Windows stores (P2)

**Goal**: the Windows calls stay checked, in the gate and in CI only.

**Independent Test**: skipped without the gate's mark; with it, both stores checked and nothing left.

- [x] T009 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, cmake/gate.cmake 101 and tests/qt/real_store/run_in_gate_only.cmake 5) [US3] Mark the gate's steps with `MG_GATE_RUN=1` in `cmake/gate.cmake`; start the program only with that mark or `GITHUB_ACTIONS=true` in `tests/qt/real_store/run_in_gate_only.cmake` (FR-006)
- [x] T010 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, windows_real_store_check.cpp; real.windows_credential_store Passed, not skipped, in gate 14, MG-1807 run 20261228T230637Z) [US3] Write `tests/qt/real_store/windows_real_store_check.cpp`: both stores, the cases of FR-008 (T019 of MG-4683, taken out of `tests/qt/test_credentials_multikey.cpp`), and the clean-up of ended runs (FR-008, FR-009)
- [x] T011 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, real_store.cmake 12-15 and tests/windows_only.cmake 35) [US3] Register test and clean-up fixture in `tests/qt/real_store/real_store.cmake` with label `real_credential_store`, lock `windows-credential-store`, 120 s and 60 s; list them in `tests/windows_only.cmake`
- [x] T012 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, specs/4683-mg-4683-keys-never-lost/amendments/001.md names real.windows_credential_store for T019) [US3] Say in `specs/4683-mg-4683-keys-never-lost/amendments/001.md` that T019 of MG-4683 is shown by this test

## Phase 6: User Story 4 - A new test can't bring the fault back (P2)

**Goal**: a named file and line for each new way around.

**Independent Test**: planted lines in a copy are each found.

- [x] T013 [US4] Write `tests/cmake/tests_off_real_store_test.cmake` and register `build.tests_off_real_store` in `tests/build.cmake`: the source rule with planted lines, and that the real-store command starts nothing without a mark (FR-006, FR-010, SC-002, SC-004)

## Phase 7: Polish and proof

- [ ] T014 Build the touched targets and run the tests of quickstart.md; logs in `MidiGenesis-tmp/w-4831/`
- [ ] T015 Plant faults one at a time and show each red without a real store (SC-006). It needs the owner's yes first.
  - red in `cli.r6_studio_keys`: the test store takes any key; the prefix alone opens it; no test record is needed; a record outside the test's folder is opened; the person's record inside the test's folder is opened (a made-up record in a planted folder); the warning is missing
  - red in `build.tests_off_real_store`: the gate script starts always; a test source names a Windows call; a practice run uses the real store
  - red in `test_mg4741_credential_guard`: a test run gets the computer's default store, seen on the stand-in. That build runs only this one test
  - red in `core.credential_guard`: the guard doesn't pass on the comparison of a stored key with an entry's check value (T020)
- [x] T016 (`closeout/converge-4831.md` section 2, outside reader at 2294b190e9: every new function has its product caller, "Nothing new is without a caller"; callers re-read at 2294b190e9 for openTestKeyRing, testRecordOnly, holdsMarked and closedStore) Name the product caller of each new function in the converge record
- [x] T017 (`closeout/box-verdicts-g14.md`, third batch, outside reader: MET, real.windows_credential_store in tests/test-audit.tsv at e0f9d1cc16, after the join b18e9a1e14) Renew the generated lists in a separate last commit
- [x] T018 (gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d: real.windows_credential_store Passed (#4082) and real.windows_credential_store_clean Passed (#4083), neither skipped; `closeout/box-verdicts-g14.md`, third batch, MET) First run in the gate: `real.windows_credential_store` and its clean-up pass, not skipped (SC-005 for a finished run). Ticked from the gate log; it also closes T019 of MG-4683
- [x] T019 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, studio_host.cpp 603, studio_keys.cpp 99 and 208-213; cli.r6_studio_keys checks the notice and Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Warn in every key command while a test store is open (FR-013), and apply the made-up rule to the real store below a test name, in `src/cli/studio/studio_core.h`, `src/cli/studio/studio_keys.cpp` and `src/cli_ws/studio_host.cpp`
- [x] T020 [US3] Pass the comparison with an entry's check value (`holdsMarked`) through the guard, in `src/ai/credential_guard.cpp`, with a case in `tests/ai/credential_guard_check.cpp`
- [x] T021 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, studio_keys.cpp 67-81, studio_core.h 96, keys_cli_check.cpp scenario 13 with made-up records only; Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Open only records inside the test's folder, never the person's, while a test store is on (FR-014), in `src/cli/studio/studio_keys.cpp`, `src/cli/studio/studio_core.h` and `src/cli_ws/studio_host.cpp`; scenario 13 of `tests/cli/studio/keys/keys_cli_check.cpp` with made-up records only; the folder in the setting of `tests/qt/real_store/windows_real_store_check.cpp`
- [x] T022 [US4] Name the computer's default store in the source check, with a planted line, in `tests/cmake/tests_off_real_store_test.cmake` (FR-010)
- [x] T023 [US4] Give a test run a default store that holds and saves nothing (FR-015), in `src/qt/credentials.cpp` and `include/midigenesis/qt/credentials.h`; case `aTestRunGetsNoRealStore` in `tests/qt/test_mg4741_credential_guard.cpp` over a stand-in

## Dependencies & Execution Order

T001, T002, then T003 to T008. T009 to T011 need T007. T013 needs T003 to T005 and T009. T014 to T018 come last, in order.

**Parallel**: T003 and T004 are separate files.

## Implementation Strategy

User stories 1 and 2 join together: the first uses the store that the second makes safe. Story 3 has to join with them, otherwise
nothing checks the Windows calls.
