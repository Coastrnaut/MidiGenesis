# Implementation Plan: Test-suite honesty and end-user failure-path tests

**Branch**: `feat/mg-691-album-export-commands` (slot 8 feature group) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: MG-835 (R6-259), docs/lab/round6/prompts.md#r6-259, preamble S3.

## Summary

Tests and one repository check only. (1) A shared CMake script checks an exact exit code and a message pattern; the
nine CLI error-path tests use it under their old names and `cli.r6_exit_codes_exact` runs all nine cases plus a planted
one. (2) Five approval-flow QSKIPs become QVERIFY2 failures. (3) `mg_repo_check test-honesty` reads the configured
CTest list (`ctest --show-only=json-v1`, produced by a driver script) and requires a reason from
tests/r6/end_user_paths/honesty-reasons.json for every pass-pattern test. (4) `gui.r6_end_user_failure_paths` (studio
runner, offscreen) and `cli.r6_end_user_failure_paths` (CMake script) hold the main failure paths.

## Technical Context

- C++20/Qt 6 tests (mg_studio_tests runner), CMake scripts (`cmake -P`), mg_repo_check subcommand (Qt-free C++).
- The prompt names scripts/check_test_honesty.py; replaced by a C++ subcommand (owner tooling rule 2026-12-04/05;
  reversible lead decision).
- Constraints: no product source change; GUI tests offscreen with a timeout; offline.

## Design

1. **tests/r6/end_user_paths/expect_exit.cmake**: `-DCMD=<a;b;c> -DCODE=N -DMESSAGE=<regex> [-DPLANT_CODE=M]`; runs the
   command, fails with `expect_exit: FAIL` unless the exit code equals CODE and stdout+stderr match MESSAGE; prints
   `expect_exit: OK`. PLANT_CODE substitutes the observed code (harness plant). The nine tests run it (no WILL_FAIL).
2. **tests/r6/end_user_paths/exit_codes.cmake** (`cli.r6_exit_codes_exact`): the nine cases in one list, each through
   expect_exit.cmake in a child process; then one planted case (observed code replaced by 1) that must fail; prints
   `r6_exit_codes_exact: OK cases=9 planted=1`.
3. **F7-02**: `QVERIFY2(row >= 0, "fixture staged no change")` at the five sites.
4. **tools/repo_check/checks/test_honesty.cpp**: `mg_repo_check test-honesty --ctest-json FILE [--reasons FILE]`.
   Reads every test with a PASS_REGULAR_EXPRESSION property; a reason entry matches by `match` (ECMAScript regex on the
   full test name) or `program` (file name of the first command word, case-insensitive). Each test must match exactly
   one entry; each entry must match at least one test; reasons non-empty. Prints `test honesty: OK tests=N reasons=R`.
   Self-test: planted list with an unlisted program, a stale entry, an empty reason, a doubly matched test.
   **tests/r6/end_user_paths/test_honesty.cmake** runs `ctest --show-only=json-v1` (with -C for multi-config) into the
   build tree, then the subcommand; registered as governance.r6_test_honesty (plain add_test, no parity record needed).
5. **tests/r6/end_user_paths/test_end_user_failure_paths.cpp** (mg_studio_tests): `approveThenUndoInWindow` and
   `aiVaryFromWindowPreviewsOnly`; environment switch `MG_R6_PLANT` (`no_undo`, `no_dialog`) withholds the step.
6. **tests/r6/end_user_paths/end_user_cli.cmake** (`cli.r6_end_user_failure_paths`): five SMF edge files
   (tests/r6/end_user_paths/edge/, written once by hand from the SMF spec) through `midigenesis validate` (named warning,
   exit 0) and `midigenesis_ws import` of the SysEx file (warning and "not imported" line); `midigenesis_ws info` and
   `history` on an empty folder (exit 3, `ws.cli.not_workspace`, folder empty, `create` then exits 0). `-DPLANT=<case>`
   drops one expected warning or substitutes the code.

## Constitution Check

- No product change; mg_core untouched (Qt-free); the new check is Qt-free C++. PASS
- No new Python. PASS
- Offline, 0 USD. PASS
- Test-first: named tests registered red before implementation. PASS

## Project Structure

```text
tests/r6/end_user_paths/{expect_exit.cmake, exit_codes.cmake, end_user_cli.cmake, test_honesty.cmake,
                         honesty-reasons.json, test_end_user_failure_paths.cpp, edge/*.mid, README.md}
tools/repo_check/checks/test_honesty.cpp
tests/cli/CMakeLists.txt, tests/generators/CMakeLists.txt, tests/playback/CMakeLists.txt (converted tests),
tests/gui/test_session_workspace.cpp, test_composer_session.cpp, test_document_workspace.cpp (F7-02),
tests/gui/CMakeLists.txt or tests/CMakeLists.txt (registrations)
```

## Known issues (reported, not fixed here)

- RP-178 F8-01 is still open: `midigenesis_ws compose` on an empty folder leaves workspace.lock and workspace.sqlite
  (create then refuses with exit 7).
- `midigenesis midi-export <missing file>` exits 4 (parse); the CLI reference lists 3 for a missing file. Pinned at 4.
- RP-178 F3-09 (implausible SMF values) produces no warning yet.
