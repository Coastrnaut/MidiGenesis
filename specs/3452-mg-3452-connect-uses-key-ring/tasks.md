# Tasks: real_validation connect uses the key ring (MG-3452)

**Input**: spec.md, plan.md, research.md, quickstart.md

## Phase 1: User Story 1 - Connect check on the key ring (P1)

- [X] T001 [US1] Refuse `--key-file` beside `--share` with exit 2 before anything runs in cmdConnect, tests/tools/real_validation.cpp (FR-003)
- [X] T002 [US1] With `--share`, open the ring with ensureRing and take the active key (mock: mock ring key; real: makeKeyRingCredentialSource over CredentialKeyVault) in tests/tools/real_validation.cpp (FR-001)
- [X] T003 [US1] Record only source "key ring", label, length and maskApiKey; register the key as a session secret, wipe it after use, record keyring.unavailable / keyring.no_usable_key with nothing sent (FR-002, FR-005)
- [X] T004 [US1] Test slot connectUsesKeyRing in tests/qt/test_real_validation_connect.cpp: exit 0, connected, label k1, key text in no file, ledger keys unchanged, both flags exit 2 (SC-001, SC-002, FR-006)

## Phase 2: User Story 2 - Key-file route unchanged (P2)

- [X] T005 [US2] Leave the key-file branch as before (now the else branch) in tests/tools/real_validation.cpp (FR-004)

## Phase 3: Polish

- [X] T006 Build and run `^test_real_validation_connect$` and the other real_validation tests (SC-003)

## Dependencies

T001-T005 in one file in order; T006 last.

Converge 2026-12-18: all tasks done; targeted tests passed in the slot (build/t3.log: 461 of 461, including this feature's tests).

## Phase 4: Convergence

- [X] T007 (2026-12-24, group 2: the slot is connectWithoutUsableRingKeyRecordsTheReason; test_real_validation_connect passed, C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log; planted-3452-ring-ignored.patch turned it and connectUsesKeyRing red with "keyfile.path_empty", spec-handover/MG-3452-plants-run-2026-12-24/) Add a slot to tests/qt/test_real_validation_connect.cpp: `connect --share research --mock yes` with a key-ring ledger that has no usable key (no active label) ends non-zero, result.json records `keyring.no_usable_key`, requests 0, and no key file is read per FR-005 (missing)
- [X] T008 Check in connectUsesKeyRing that the share's spend file is unchanged after a key-ring connect, besides the ledger's keys per FR-006 (partial) (2026-12-30: gate run 20261230T071838Z at 28eb1d3d34, test-product.log: test_real_validation_connect Passed)
- [X] T009 Check in connectUsesKeyRing that the command's stdout and stderr hold no key text per SC-002 (partial) (2026-12-30: the same gate run and test; the capture is shown to hold the command's output first)

## Gate 4c review (2026-12-25)

- T008 and T009 open: connectUsesKeyRing (tests/qt/test_real_validation_connect.cpp:245) compares the ledger's keys and scans output files for the key, but checks neither the share's spend file nor stdout/stderr; test_real_validation_connect passed in gate 4c.
