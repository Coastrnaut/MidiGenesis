# Tasks: Package check refuses test-only libraries (MG-2096)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/check.md
**Tests**: requested by the acceptance (CTest `backlog.cap_0490b.ac01_refuse_test_dll_in_package`).

## Phase 1: Setup

- [ ] T001 Read staticChecks, cases() and completePackage in tools/repo_check/checks/check_package.cpp and the mg_add_repo_check helper (cmake/MidiGenesisRepoCheck.cmake)

## Phase 2: Foundational

(none: the rule lives in the existing check)

## Phase 3: User Story 1 (P1) — a package with the Qt test framework fails

**Independent test**: `mg_repo_check check-package --self-test`.

- [ ] T002 [US1] In tools/repo_check/checks/check_package.cpp add `isTestOnlyLibrary(lowerName)`: prefixes `qt6test`, `qt5test`, `qt6quicktest`, `qt5quicktest`, `gtest`, `gmock`, `catch2`, `boost_unit_test_framework`, `boost_prg_exec_monitor` with suffix `.dll`, or prefixes `libqt6test.so`, `libqt5test.so`; report `test-only library shipped: <path>` in staticChecks beside the excluded-component rule
- [ ] T003 [US1] Add planted cases to cases() in tools/repo_check/checks/check_package.cpp: complete package + `bin/Qt6Test.dll`, + `bin/qt6testd.dll`, + `bin/gtest.dll` (exit 1, the line), + `plugins/x/Qt6Test.dll` (exit 1), + `bin/gtest.dll` and `bin/gmock.dll` (exit 1, one line each), + `bin/latest.dll` (exit 0)
- [ ] T004 [US1] Create tests/repo_check/batches/g005.cmake registering `mg_add_repo_check(NAME backlog.cap_0490b.ac01_refuse_test_dll_in_package CHECK check-package ARGS --self-test PASS_REGULAR_EXPRESSION "<the self-test OK line>")`

## Phase 4: Polish

FR-002 (ZIP packages) needs no new code: cmake/check_package.cmake extracts the ZIP and runs the same static check; T005 runs its test.

- [ ] T005 Re-run `cmake --preset windows-msvc-ninja`, build mg_repo_check through the build token and run `ctest -R "^backlog[.]cap_0490b[.]ac01_refuse_test_dll_in_package$|^governance[.]qt_attribution$|^governance[.]r6_install_without_python$"`

## Dependencies

Setup → US1 → Polish.

## Parallel opportunities

T004 can be written while T002/T003 are coded.

## Implementation strategy

One story; commit after it.
