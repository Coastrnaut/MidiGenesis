---

description: "Task list for MG-865 (R6-289) DAW import runners and owner device checks as CMake scripts"

---

# Tasks: DAW import runners and owner device checks as CMake scripts

**Input**: Design documents from `specs/865-mg-865-daw-import-runners-and-owner-device-checks-as-cm/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/owner-cmake-scripts.md, quickstart.md

**Tests**: required (test-first). Named tests: `governance.owner_scripts`, `governance.owner_scripts_selftest`,
`governance.r6_owner_tools_cmake`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Record the `ctest --preset windows-msvc-release -N` name list before any change in .autonomy/evidence/MG-865/ctest-names-before.txt
- [X] T002 [P] Create the stand-in program (standard C++ only; appends argv to `$MG_STANDIN_MARKER`; modes `reaper-done`, `exit`, `sleep`) in tests/repo_check/drivers/owner_standin.cpp

## Phase 2: Foundational

- [X] T003 Create the shared helpers (say, exit code, redact, log, evidence folder `owner-<stamp>[-n]`, UTC stamp, Qt bin from CMakeCache, Release runner lookup without starting a process, program lookup with `--list` for real runs) in cmake/owner/owner_common.cmake
- [X] T004 Register target `mg_owner_standin` and `governance.r6_owner_tools_cmake` (test-first: its driver cases fail until the scripts exist) in tests/repo_check/batches/r6-289.cmake; `governance.owner_scripts` and `governance.owner_scripts_selftest` stay on the Python check in tests/governance/CMakeLists.txt until the switch commit T022 (no temporary names); the subcommand's planted cases are run directly with `mg_repo_check owner-scripts --self-test` until then

## Phase 3: User Story 1 - DAW import runners from CMake (P1)

**Goal**: REAPER and Live runners as cmake -P scripts. **Independent test**: `governance.r6_owner_tools_cmake` REAPER and Live cases.

- [X] T005 [US1] Write the failing driver cases for US1 scenarios 1-6 (stand-in REAPER done/exit/timeout, absent REAPER skipped 4, timeout cap 300/1800 refused, Live stage/wait/cleanup on a scratch APPDATA, sha256 mismatch, already staged, existing project folder, absent default set skipped 4) in tests/repo_check/drivers/r6-289-owner-tools.cmake
- [X] T006 [US1] Implement the REAPER runner (cap 300 s; `SKIPPED` exit 4 when REAPER absent; `execute_process(<reaper> -nosplash -new <lua> TIMEOUT)`; done/exited/timeout outcome; redacted `reaper-run.log`) in cmake/owner/reaper_import.cmake
- [X] T007 [US1] Make the Lua script quit REAPER itself after the done marker (noprompt scratch project, action 40004, pcall; `MG_REAPER_NO_QUIT=1` keeps it open) and update its runner reference in scripts/daw/reaper_import_check.lua
- [X] T008 [US1] Implement the Live runner (stage/wait/cleanup; cap 1800 s; all checks and sha256 before creating anything; `SKIPPED` exit 4 without the default set; config.json via string(JSON); wait by polling the done file; cleanup without process polling) in cmake/owner/ableton_import.cmake
- [X] T009 [P] [US1] Update the staging reference in the comments of scripts/daw/ableton/MidiGenesisCheck/__init__.py

## Phase 4: User Story 2 - GPU console and MIDI device checks from CMake (P1)

**Goal**: the two device checks as cmake -P scripts. **Independent test**: `governance.r6_owner_tools_cmake` GPU and MIDI cases.

- [X] T010 [US2] Add the failing driver cases for US2 scenarios 1-3 (RDP refused exit 3 with no evidence, tools not built exit 2 for GPU and MIDI with no evidence, bad KIND exit 1) in tests/repo_check/drivers/r6-289-owner-tools.cmake
- [X] T011 [US2] Implement the GPU console check (SESSIONNAME `^RDP-` refusal before any lookup; host facts via cmake_host_system_information; QT_OPENGL=desktop and windows platform; benchmarks with TIMEOUT; frame_budget_check record when Python exists; software renderer label; redacted evidence) in cmake/owner/gpu_console_check.cmake
- [X] T012 [US2] Implement the MIDI device check (KIND physical|virtual; ports by name; OBSERVED; list/out/listen/round trip via midi_roundtrip_probe; MG-521 and MG-523 evidence with one stamp) in cmake/owner/midi_device_check.cmake
- [X] T013 [US2] Inline the ten helper functions into scripts/owner/hyperv-clean-vm.ps1 and drop its dot-source of owner-common.ps1

## Phase 5: User Story 3 - Dry runs start nothing (P1)

**Goal**: every dry run prints its plan and starts nothing. **Independent test**: `governance.r6_owner_tools_cmake` dry-run cases.

- [X] T014 [US3] Add the failing dry-run cases (all four scripts: exit 0, `<name>: DRY RUN OK`, stand-in marker absent, no evidence, nothing staged) in tests/repo_check/drivers/r6-289-owner-tools.cmake
- [X] T015 [US3] Make every dry-run path return before any execute_process of a program other than `cmake -E` in cmake/owner/*.cmake

## Phase 6: User Story 4 - owner-scripts check (P2)

**Goal**: `mg_repo_check owner-scripts`. **Independent test**: `governance.owner_scripts_selftest`.

- [X] T016 [US4] Write the self-test planted cases first (stray .ps1, powershell/cmd/download/profile path in a CMake script, missing dry run, late GPU refusal, missing QT_OPENGL=desktop, missing physical/virtual rule, missing caps/SKIPPED, the old Hyper-V cases, guide naming a deleted script, guide missing a new command) in tools/repo_check/checks/owner_scripts.cpp
- [X] T017 [US4] Implement the rules of plan §Repository check (ERROR lines, `owner_scripts_check: OK (...)`) in tools/repo_check/checks/owner_scripts.cpp
- [X] T018 [US4] Update the owner guide (four cmake commands, exit codes, accepted losses, hyperv kept) in docs/lab/owner/owner-validation.md and the REAPER/Live re-run steps in docs/guides/daw-compatibility.md
- [X] T019 [P] [US4] Update the owner-only table to the new commands in docs/lab/engineering/release/packaging.md and the fixture list and mutation strings in scripts/release_docs_check.py
- [X] T020 [P] [US4] Update the owner check sources in scripts/final_reconcile.py

## Phase 7: Parity, switch and polish

- [X] T021 Write and run the parity driver (old Python check vs `mg_repo_check owner-scripts` on the current tree and planted cases; each PowerShell runner vs its CMake successor on dry runs and negative paths under out/) in .autonomy/evidence/MG-865/parity_run.py; write .autonomy/evidence/MG-865/parity.md and tests/repo_check/parity/r6-289.json
- [X] T022 Switch commit: move `governance.owner_scripts` and `governance.owner_scripts_selftest` to the subcommand in tests/repo_check/batches/r6-289.cmake, remove them from tests/governance/CMakeLists.txt, and delete scripts/owner_scripts_check.py, scripts/owner/owner-common.ps1, scripts/owner/gpu-console-check.ps1, scripts/owner/midi-device-check.ps1, scripts/daw/run_reaper_import.ps1, scripts/daw/run_ableton_import.ps1 in the same commit
- [X] T023 Re-run `cmake --preset windows-msvc`; record `ctest -N` names after and the diff (switch commit: empty; whole feature: only `+governance.r6_owner_tools_cmake`) in .autonomy/evidence/MG-865/ctest-names-after.txt and ctest-names.diff
- [X] T024 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.owner_scripts|governance\.owner_scripts_selftest|governance\.r6_owner_tools_cmake)"` gives Total Tests: 3
- [X] T025 Run the named tests (Release) and `ctest -R "^(governance|docs)\."`; log to .autonomy/evidence/MG-865/named-tests.log
- [X] T026 Core-release build and tests: skipped (B6, gate covers); recorded in .autonomy/evidence/MG-865/summary.md
- [X] T027 Merge main, Release build, full Release ctest; evidence (command, exit code, log sha256, revision) in .autonomy/evidence/MG-865/summary.md; redact user paths from every committed log
- [X] T028 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final P9 report

## Dependencies & Execution Order

- Phase 1 -> Phase 2 -> US1, US2, US3 (US3 depends on the scripts of US1/US2) -> US4 -> Phase 7.
- T021 needs the old files present and the new ones built; T022 follows T021.

## Parallel Opportunities

- T002 with T001; T009 with T006-T008; T019 and T020 with T018.

## Implementation Strategy

MVP = US1 (DAW runners) with its driver cases; then US2, US3, US4; parity and the switch commit last so the old files
exist while their successors are compared.
