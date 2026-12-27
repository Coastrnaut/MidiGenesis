# Tasks: A test run can never read, overwrite or delete the person's stored keys

**Input**: Design documents from `specs/4741-mg-4741-credential-store-test-guard/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/credential-guard.md

**Tests**: required (FR-009, SC-004). Every refusal test uses a recording stand-in; no test puts a real target name in front of a
real store, also not while a fault is planted.

## Phase 1: Setup

- [ ] T001 List the tests that reach a real platform store and the target names they use, from `tests/qt`, `tests/gui`, `tests/ai`, `tests/cli` and `tests/r7`; record the result in `specs/4741-mg-4741-credential-store-test-guard/research.md` (R2)

## Phase 2: Foundational

- [ ] T002 Add the rule in `include/midigenesis/ai/credential_guard.h` and `src/ai/credential_guard.cpp`: a test target "starts with `MidiGenesis/test/` and is longer than that"; the refusal has code `cred.live_refused` and the contract's message (FR-002, FR-004)
- [ ] T003 Put the three Windows system calls behind an interface in `include/midigenesis/qt/credentials.h` and `src/qt/credentials.cpp`, with the same calls, codes and messages; the store takes the real one by default (FR-007, research R3)
- [ ] T004 Add the test factory for the platform store in `include/midigenesis/qt/credentials.h` and read it in `makePlatformCredentialStore` in `src/qt/credentials.cpp` (research R4)

## Phase 3: User Story 1 - The person's keys are safe while tests run (P1)

**Goal**: no read, write or delete of a real target under the guard.

**Independent Test**: the recording stand-ins count 0 calls for each kind of real target.

- [ ] T005 [P] [US1] Write `tests/ai/credential_guard_check.cpp` and register `core.credential_guard` in `tests/core/CMakeLists.txt`: the rule with the near-miss names of the spec's Edge Cases, the key-ring guard over a counting store, and the source check that `src/cli_ws/studio_host.cpp` creates each real store inside the guard (FR-002, FR-005, research R5)
- [ ] T006 [P] [US1] Write `tests/qt/test_mg4741_credential_guard.cpp`: Windows, Keychain and Secret Service stores over stand-ins, for the Claude key, a ring key and a server token; read, write and delete give 0 calls; the message holds no key (FR-001, FR-003, FR-004, FR-006)
- [ ] T007 [P] [US1] Write `tests/gui/test_mg4741_window_default_store.cpp`: a window with no store named opens with "no key stored"; saving and removing are refused and shown; the stand-in counts 0 calls (US1 scenarios 1 and 2)
- [ ] T008 [US1] Ask the rule before each system call in `src/qt/credentials.cpp`, `src/qt/credentials_keychain.cpp` and `src/qt/credentials_secret_service.cpp` (FR-001, FR-003, FR-004)
- [ ] T009 [US1] Add the key-ring guard to `src/ai/credential_guard.cpp` and create the real stores inside it in `src/cli_ws/studio_host.cpp` (FR-005)
- [ ] T010 [US1] Report a refused "remove key" with `cred.live_refused` in `src/qt/ai_account.cpp` and show it in `src/gui/panels.cpp` (FR-008)

## Phase 4: User Story 2 - Tests of the store itself keep working (P1)

**Goal**: a made-up key under a test target is written, read and deleted under the guard.

**Independent Test**: the three steps succeed with the variable set.

- [ ] T011 [US2] Add the test-target cases to `tests/qt/test_mg4741_credential_guard.cpp` and `tests/ai/credential_guard_check.cpp` (SC-002)
- [ ] T012 [P] [US2] Rename the target in `tests/gui/test_provider_panel.cpp` to `MidiGenesis/test/mg172-<random>` and give `tests/qt/key_custody_recovery_check.cpp` a test target (FR-010)

## Phase 5: User Story 3 - A person using the program sees no change (P1)

**Goal**: without the variable, everything reaches the store as before.

**Independent Test**: one stand-in call per action, for real names too.

- [ ] T013 [US3] Add the guard-off cases to `tests/qt/test_mg4741_credential_guard.cpp` and `tests/ai/credential_guard_check.cpp`: one call per action, same codes and messages (FR-007, SC-003). Not in the window test: with the guard off a window looks for live models

## Phase 6: Polish and proof

- [ ] T014 Build the three test runners and `midigenesis_ws`; run the new tests and the tests that name a store, except the ten of T018; keep the logs in `MidiGenesis-tmp/w-4741/`
- [ ] T015 Plant faults one at a time (rule accepts every name; Windows, Keychain, Secret Service each without the question; key-ring guard passes everything; host store outside the guard; account page hides the refusal) in `src/ai/credential_guard.cpp`, `src/qt/` and `src/cli_ws/studio_host.cpp`; show each red, then take it out and show green (SC-004)
- [ ] T016 Run the window, Qt, AI and command-line suites, except the tests of T018, and list each test whose result differs from the parent commit's (SC-005); fix tests that relied on the real store
- [ ] T017 Name the product caller of each new function in the converge record of `specs/4741-mg-4741-credential-store-test-guard/`
- [ ] T018 First run in the gate: the ten tests that write made-up keys to the real Windows store, and `cli.r6_studio_catalog_sufficiency`; the gate shows the three points of `specs/4741-mg-4741-credential-store-test-guard/quickstart.md` ("First run in the gate") (FR-010, SC-002, SC-005)
- [ ] T019 [US1] Give no default key-ring record with the guard on: `defaultKeyRingRecordAllowed` in `src/ai/credential_guard.cpp`, asked in `src/cli_ws/studio_host.cpp`, `src/qt/key_ring_vault.cpp` and `tests/tools/real_validation.cpp`; test `cli.mg4741_key_record_guard` in `tests/cli/studio/keys/key_record_check.cpp` over a planted folder, red with the question taken out (FR-005, SC-006)
- [ ] T020 [US1] Let the key window refuse add, remove and set-cap when it has no record: `recordNamed` in `src/gui/keys_panel.cpp`; test `withoutARecordNothingIsTouched` in `tests/cli/studio/keys/test_keys_panel.cpp` (`gui.r6_keys_panel`) with an in-memory store and a planted working folder, red with the question taken out (FR-005)

## Dependencies & Execution Order

T001, then T002-T004, then T005-T007 with T008-T010, then T011-T013, then T014-T017. The three stories share the rule; US2 and US3 add
cases to the files of US1.

**Parallel**: T005, T006 and T007 are separate files; T012 is independent of them.

## Implementation Strategy

US1 is the smallest useful delivery, but US2 must join with it, because the store's own tests would fail otherwise.
