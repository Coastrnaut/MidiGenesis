# Tasks: MG-5234 The studio can start with a profile of its own

**Input**: Design documents from `specs/5234-mg-5234-studio-profile-switch/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/profile-switch.md, quickstart.md

**Tests**: asked for (tests before code). Until T017 is green, no `studio.startup*`, `release.offline_smoke`,
`release.offline_pre_acceptance` and `gui.studio_missing_runtime` is run, and the studio is not started by hand.

A box is ticked only from a build log, a test log or an outside reader's report that is named beside it.
Without a name beside it the source is the outside reader's `closeout/converge-5234.md` (read at 2307dab05e, 2026-12-27),
together with the logs that report names: `slot4-next/5234-test4.log`, `5234-own1.log` and `5234-own2.log`.

## Phase 1: Setup

- [x] T001 Declare the unit in `include/midigenesis/qt/studio_profile.h` with `src/qt/studio_profile.cpp` answering as today (no profile), so that the tests compile (the build takes every file of the folder)
- [x] T002 Move the body of `src/gui/main.cpp` to `runStudio` in `src/gui/studio_start.h` and `src/gui/studio_start.cpp` with no change in behaviour; the callers of research R2 ask the unit for the folders, which still answers as before

## Phase 2: Tests first (red)

- [x] T003 [P] [US4] Unit test `tests/qt/test_studio_profile.cpp`: the accepted and refused forms of the switch; each unusable folder; a folder in, on, above and by link into one of the stand-in person's places; the same settings file with and without a file name; folders; the key store in memory, asked before the stand-in person's
- [x] T004 [P] [US1] Proof `tests/gui/test_studio_own_profile.cpp`: `runStudio` with an own profile and a song folder leaves the stand-in person's files as they were (name, size, SHA-256) and asks their key store nothing; every start option; the environment variables of the consent record and the name list name the stand-in's files and are not used; nothing of the stand-in's settings shows in the window; the control start without the switch changes the files and asks the store; the refusals open no window and end with 2
- [x] T005 [P] [US3] In `tests/gui/test_studio_own_profile.cpp`: the note in the status bar; the second start finds the song; a key is gone after the close and in no file of the folder
- [x] T006 [P] [US2] Guard `tests/cmake/studio_own_profile_test.cmake` with planted cases: a start without the switch, an unknown file that names the program, a source line that asks for a person's place directly
- [x] T007 Register the guard (T006) in `tests/gui/studio_own_profile.cmake`, included by `tests/CMakeLists.txt`; T003 to T005 are registered by their file names
- [x] T008 Build the test programs and show T003 to T006 red for the reason meant (the control in T004 is green), without starting the real program; log named: `slot4-next/5234-red.log` at 25dc32f67e (test_studio_profile 18 failed, 6 passed; test_studio_own_profile 14 failed, 3 passed, the control seesAStartWithoutTheSwitch among them; build.studio_own_profile 10 findings)

## Phase 3: User Story 4 - a folder that cannot be used is refused (P1)

**Goal**: No silent fall-back. **Independent test**: `test_studio_profile`.

- [x] T009 [US4] `src/qt/studio_profile.cpp`: `profileFolderFromArguments`, `openStudioProfile` with the codes `profile.arguments`, `profile.folder`, `profile.persons_place`
- [x] T010 [US4] `src/gui/studio_start.cpp`: the switch first, before `--monitor` and before any window; error line, exit code 2, message box only in a normal start

## Phase 4: User Story 1 - a test start leaves the person's things alone (P1)

**Goal**: All places come from the profile. **Independent test**: `test_studio_own_profile`.

- [x] T011 [US1] `src/qt/studio_profile.cpp`: `useStudioProfile` (settings place, folders, key store in memory) and the folder functions
- [x] T012 [US1] `src/qt/credentials.cpp`: the profile's store first in `makePlatformCredentialStore`
- [x] T013 [P] [US1] `src/workspace/consent_store.cpp`, `include/midigenesis/workspace/consent_store.h`, `src/workspace/name_list.cpp`: `setUserSettingsFolder`
- [x] T014 [US1] The window's options come from the profile in `src/gui/studio_start.cpp` (the callers of research R2 were moved in T002)
- [x] T015 [US1] The starters of the contract use the switch: `tests/qt/CMakeLists.txt`, `tests/qt/studio_startup_workspace.cmake`, `tests/gui/studio_missing_runtime_test.cpp`, `tools/repo_check/checks/offline_probe.cpp`, `cmake/check_package.cmake` (it makes the start of `check-package --launch`), `tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake`, `tests/macos/bundle_smoke.cmake`, `.github/workflows/linux-ci.yml`

## Phase 5: User Stories 2 and 3

- [x] T016 [US3] The status-bar note in `src/gui/mainwindow.cpp`; the second line of `--smoke-window` in `src/gui/studio_start.cpp`
- [x] T023 [US3] Key texts (FR-012): `keyStoreWords` in `src/qt/studio_profile.cpp`, used by `src/gui/connect_claude_dialog.cpp`, `src/gui/ai_settings_page.cpp`, `src/gui/panels.cpp`, `src/gui/provider_studio.cpp`, `src/gui/guided_tour.cpp` and `src/qt/ai_account.cpp`; test `keyTextsNameTheStoreInUse` in `tests/gui/test_studio_own_profile.cpp`; the guard's fourth rule
- [x] T024 [US2] The guard also reads `src/workspace` and finds settings opened by organisation and application, and the Windows calls for known folders; planted cases (FR-010)
- [x] T025 [US4] Tests: a folder elsewhere in the documents is used, the documents folder itself is refused (`tests/qt/test_studio_profile.cpp`); settings opened without a name are the profile's when the offer at the start reads them (`tests/gui/test_studio_own_profile.cpp`)
- [x] T026 The rule for starts outside the repository (FR-013) in `docs/guides/build.md` and `cmake/drop_match.cmake`
- [x] T027 [US1] `release.offline_pre_acceptance` starts with a stored acceptance, after a control start with a stored refusal (`tools/repo_check/checks/offline_probe.cpp`); test `anEarlierAcceptanceIsNoYesNow` in `tests/gui/test_studio_own_profile.cpp`; both green in `slot4-next/5234-ownA4.log` (this commit's tree)
- [x] T028 [US1] A documents folder of its own for every program of the Qt test runners (`tests/support/mg_test_runner_main.cpp`, FR-014); `initTestCase` in `tests/qt/test_studio_profile.cpp`; green in `slot4-next/5234-ownA4.log` (this commit's tree)
- [x] T017 [US2] Build; `build.studio_own_profile`, `test_studio_profile` and `test_studio_own_profile` green; log named: `slot4-next/5234-test4.log` (the tree committed as 2307dab05e)
- [x] T018 [US3] `tests/qt/studio_startup_own_profile.cmake` (`studio.startup_own_profile`): the real program twice with one profile, then the refusals; registered in `tests/gui/studio_own_profile.cmake`; green in `slot4-next/5234-own1.log` at 2307dab05e

## Phase 6: Polish

- [x] T019 (outside reader's report `closeout/boxes-gate12.md`, read at 6ce317f03b: the named tests green in gate 11, MG-1807 run 20261228T052659Z, log test-product.log; governance.gate_build_manifest in `slot4-next/5234-ownA4.log` at 8717bbf513) After T017: the `studio.startup*` tests, `release.offline_smoke`, `release.offline_pre_acceptance`, `gui.studio_missing_runtime`, the package-check drivers and the tests of every changed area green; log named
- [x] T020 [P] `docs/guides/quickstart.md`: the switch beside `--workspace` and `--monitor`; the sentence in `docs/guides/privacy-security.md` about the probe
- [x] T021 (outside reader's report `closeout/boxes-gate12.md`, read at 6ce317f03b: the lists commit d8fe504ac5; its list tests green in gate 11, MG-1807 run 20261228T052659Z) Renew the generated lists the new files need, in a commit of its own
- [x] T022 (outside reader's report `closeout/boxes-gate12.md`, read at 6ce317f03b: `slot4-next/faults-5234/`, LIST.txt and 17 patches, not run; fr004-persons-place-accepted.patch must be renewed before a run) Planted-fault patches written for the lead (not run): one per requirement FR-001 to FR-014 where a fault can be planted, outside the repository

## Dependencies & Execution Order

- T001, T002 → T003 to T007 → T008 → T009 to T016, T023 to T028 → T017 → T018, T019 → T021 → T022. T020 any time.
- User Story 4 before User Story 1: a profile must be refused correctly before anything uses it.
- [P]: different files.

## Parallel example

T003, T004 and T006 are three separate files and can be written side by side; T013 stands apart from T011 and T012.

## Implementation Strategy

The smallest useful step is Phase 1 to 4: the switch works and every starter uses it. The note and the second-start check
follow. One group, one merge.
