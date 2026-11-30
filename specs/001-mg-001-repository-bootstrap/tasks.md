# Tasks: MG-001 Repository bootstrap

**Input**: Design documents from `/specs/001-mg-001-repository-bootstrap/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: Required (constitution §V test-first). This is a backfill of commit `e690778`: tasks
marked `[x]` are verified by the local logs `.autonomy/logs/{configure,build-debug,build-release,
ctest-debug,ctest-release,configure-core,build-core,ctest-core,install}.log` (exit 0 each).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Create root build definition with C++20, x64 guard and options in CMakeLists.txt (FR-001, FR-004)
- [x] T002 [P] Add warnings-as-errors and deterministic flags in cmake/MidiGenesisCompilerFlags.cmake (FR-005, FR-015)
- [x] T003 [P] Add Qt discovery (prefix path → QTDIR → default installer root), Qt ≥ 6.5 and MinGW refusal in cmake/MidiGenesisQt.cmake (FR-010, FR-013, FR-016)
- [x] T004 [P] Add configure/build/test/install presets for Visual Studio 2026 x64 in CMakePresets.json (FR-004, FR-013, SC-005)
- [x] T005 Ignore build outputs and user presets in .gitignore (FR-010)

## Phase 2: Foundational

- [x] T006 Define module-to-target mapping (mg_core without Qt, midigenesis, mg_qtsupport, mg_gui, midigenesis_studio) in src/CMakeLists.txt, src/qt/CMakeLists.txt, src/gui/CMakeLists.txt (FR-001–FR-003)
- [x] T007 Register tests with "no tests = error" presets and Qt runtime PATH/offscreen environment in tests/CMakeLists.txt (FR-006, FR-007, FR-014)

## Phase 3: User Story 1 - Contributor builds from a fresh checkout (P1)

**Independent test**: `cmake --preset windows-msvc`, then Debug and Release builds succeed with 0 warnings.

- [x] T008 [US1] Implement core library sources in src/core/*.cpp and src/midi/smf.cpp with headers in include/midigenesis/ (FR-001, FR-002)
- [x] T009 [US1] Run Debug and Release builds; logs .autonomy/logs/build-debug.log, build-release.log exit 0 (SC-001)

## Phase 4: User Story 2 - Automated smoke tests (P1)

**Independent test**: `ctest --preset windows-msvc-debug|release` passes ≥ 4 tests.

- [x] T010 [P] [US2] Write core smoke round-trip test in tests/core_standalone/main.cpp (FR-006)
- [x] T011 [P] [US2] Write QtTest suites tests/unit/test_core_model.cpp, test_midi.cpp, test_project.cpp (FR-006)
- [x] T012 [US2] Add cli.version and cli.usage_exit_code tests in tests/CMakeLists.txt per contracts/cli.md (FR-008)
- [x] T013 [US2] Implement CLI --version/usage in src/cli/main.cpp (FR-008)
- [x] T014 [US2] Run CTest Debug and Release; logs ctest-debug.log, ctest-release.log show 7/7 pass (SC-002)

## Phase 5: User Story 3 - Clear module ownership (P2)

**Independent test**: core-only preset builds and passes with no Qt in CMake cache.

- [x] T015 [US3] Add windows-msvc-core presets in CMakePresets.json (FR-011)
- [x] T016 [US3] Build/test core-only configuration; ctest-core.log 3/3 pass and CMakeCache has 0 Qt6 entries (SC-004)

## Phase 6: User Story 4 - Studio startup (P3)

**Independent test**: `midigenesis_studio --smoke-test` exits 0 offscreen in < 60 s.

- [x] T017 [US4] Implement main window and --smoke-test in src/gui/mainwindow.cpp and src/gui/main.cpp (FR-009)
- [x] T018 [US4] Register studio.startup test with 60 s timeout in tests/CMakeLists.txt (FR-014, SC-003)

## Phase 7: Polish & Cross-Cutting

- [x] T019 Install LICENSE/README with binaries and deploy Qt runtime in cmake/MidiGenesisInstall.cmake; install.log exit 0 (FR-012, FR-016)
- [x] T020 Commit gate evidence: allow `.autonomy/**/*.log` in .gitignore, record runs under .autonomy/evidence/MG-001/ with hashes and source revision (FR-017)
- [x] T021 Add build instructions to README.md matching quickstart.md (SC-005)

## Dependencies

Setup → Foundational → US1 → (US2, US3 in parallel) → US4 → Polish. US4 depends on US1 only.

## Parallel Example

T002, T003, T004 touch different files; T010 and T011 are independent test files.

## Implementation Strategy

MVP = US1 + US2 (buildable and tested). US3 guards architecture; US4 proves the GUI deliverable.
