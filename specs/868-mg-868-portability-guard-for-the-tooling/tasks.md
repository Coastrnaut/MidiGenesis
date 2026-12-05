# Tasks: Portability guard for the tooling (MG-868, R6-292)

**Input**: design documents in `specs/868-mg-868-portability-guard-for-the-tooling/` (spec.md, plan.md, research.md,
data-model.md, contracts/tooling-portable.md, quickstart.md)
**Tests**: required (test-first). Named tests: `governance.r6_tooling_portable`, `governance.r6_tooling_portable_selftest`.
Planted case names follow plan.md §Traceability.

## Phase 1: Setup

- [x] T001 Create the check skeleton `tooling-portable` (MG_REPO_CHECK registration, run returning exit 1 "not
  implemented", empty selfTest) in tools/repo_check/checks/tooling_portable.cpp
- [x] T002 Register both CTests with mg_add_repo_check (PASS_REGULAR_EXPRESSION `tooling portable: OK` and
  `tooling-portable self-test: OK`) in tests/repo_check/batches/r6-292.cmake, add the parity record with empty
  `replaces` in tests/repo_check/parity/r6-292.json, and the pointer comment in tests/governance/CMakeLists.txt
- [x] T003 Re-run `cmake --preset windows-msvc`, build mg_repo_check (Release, -j 8 below normal) and confirm the count
  check lists 2 tests and both fail (test-first baseline)

## Phase 2: Foundational

- [x] T004 Implement the guarded-file selection (tools/**, tests/oracles/**, top-level cmake/*.cmake, CMake files under
  tests/, C++ under tests/repo_check/drivers/; C++/CMake/script-file classification) in
  tools/repo_check/checks/tooling_portable.cpp
- [x] T005 Implement the C++ lexer (comments and literals blanked with line numbers kept, raw strings, directives
  returned separately with continuation) in tools/repo_check/checks/tooling_portable.cpp
- [x] T006 Implement the CMake lexer (invocations with argument kind and line; line and bracket comments dropped) in
  tools/repo_check/checks/tooling_portable.cpp
- [x] T007 Implement the allowlist table with entries "file, rules, kind (permanent | temporary with successor |
  exclusion), reason (non-empty)" and the result logic (ALLOWED, RESOLVED, stale permanent entry = DEFECT, exit codes
  0/1/2) in tools/repo_check/checks/tooling_portable.cpp

## Phase 3: User Story 1 - A Windows API enters the tooling (P1)

**Independent test**: self-test cases fail the planted C++ trees with the expected rule.

- [x] T008 [US1] Write planted cases `win-header-tools`, `win32-call-createprocess`, `win32-call-cocreate`,
  `shell-launch-system`, `shell-launch-popen`, `shell-launch-wpopen-oracles`, `import-directive`, `msvc-pragma-lib`
  (each expects exit 1 and `DEFECT <file>:<line> [<rule>]`) in tools/repo_check/checks/tooling_portable.cpp; run and see
  them fail
- [x] T009 [US1] Implement the C++ rules win-header, import-directive, msvc-pragma-lib, win32-call, shell-launch in
  tools/repo_check/checks/tooling_portable.cpp until T008 passes

## Phase 4: User Story 2 - A shell call enters a CTest driver (P1)

**Independent test**: self-test cases fail the planted CMake trees and script files with the expected rule.

- [x] T010 [US2] Write planted cases `shell-command-powershell-driver`, `shell-command-cmd-c`, `shell-command-cmd-exe`,
  `win-cmake-registry`, `win-cmake-msproject`, `win-import-lib`, `shell-script-file-ps1`, `shell-script-file-bat` in
  tools/repo_check/checks/tooling_portable.cpp; run and see them fail
- [x] T011 [US2] Implement the CMake rules shell-command, win-cmake, win-import-lib and the shell-script-file rule in
  tools/repo_check/checks/tooling_portable.cpp until T010 passes

## Phase 5: User Story 3 - Rule statements and the current tooling pass (P1)

**Independent test**: governance.r6_tooling_portable passes on the repository; non-hit cases pass.

- [x] T012 [US3] Write planted cases `nonhit-comments`, `nonhit-data`, `nonhit-scope`, `nonhit-member`, `line-numbers`,
  `allow-used`, `allow-other-rule`, `allow-stale`, `allow-temporary-resolved`, `unreadable` (exit 2 through an injected
  failing reader) in tools/repo_check/checks/tooling_portable.cpp; run and fix until they pass
- [x] T013 [US3] Run the scan on the current tree, decide every hit (allowlist with reason or follow-up), fill the
  allowlist per plan §Allowlist and make governance.r6_tooling_portable pass in tools/repo_check/checks/tooling_portable.cpp

## Phase 6: Polish and evidence

- [x] T014 Time the scan on the repository (< 5 s, SC-004) and record it
- [x] T015 Merge main (commit at once), re-run cmake configure, rebuild Release, rerun the scan on the merged tree and
  handle any new hit (report it)
- [x] T016 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_tooling_portable|governance\.r6_tooling_portable_selftest)"`
  gives Total Tests: 2; run the named tests; run governance.r6_repo_check_batch_parity and governance.r6_repo_check_helpers
- [x] T017 Full Release ctest (`ctest --preset windows-msvc-release -j 8`, below normal); rerun load timeouts alone;
  core-release build and tests skipped (B6, gate covers)
- [x] T018 Write .autonomy/evidence/MG-868/portability.md (commands, exit codes, log sha256, revision, allowlist with
  reasons, current-tree hits with dispositions, follow-ups; repository-relative paths only, no home paths)
- [x] T019 Checklist count 0 (`grep -c "\- \[ \]" specs/868-mg-868-portability-guard-for-the-tooling/checklists/*.md`)
  and final report (P9)

## Dependencies

Setup (T001-T003) -> Foundational (T004-T007) -> US1 (T008-T009) and US2 (T010-T011) in either order -> US3
(T012-T013) -> Polish (T014-T019). All code tasks touch one file, so no [P] markers.

## Implementation strategy

MVP is US1 + US2 (the planted hits fail); US3 makes the guard usable on the real tree. Commit WIP after each phase.

## Phase 7: Convergence

- [ ] T020 Print the allowlist reason on every ALLOWED line (`ALLOWED <file>:<line> [<rule>] <text> (<reason>)`) and assert it in the allow-used planted case in tools/repo_check/checks/tooling_portable.cpp per US3/AC4 and contracts/tooling-portable.md (partial)
