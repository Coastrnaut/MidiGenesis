# Tasks: Platform seam for process, environment and error mode, and the campaign on it (MG-986)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/platform-seam.md, quickstart.md
**Tests**: requested by the spec (FR-006, FR-007): `core.r7_platform_seam`, `core.r7_campaign_identity`.

## Phase 1: Setup

- [X] T001 Build the unchanged base (main edd176914) in build/windows-msvc-ninja/Release through the build token (baseline for the pins)

## Phase 2: Foundational (pins before any campaign change)

- [X] T002 [US2] Write tests/core_standalone/r7_campaign_identity_check.cpp: run tests/fixtures/campaign_small.json through `runCampaign` into a fresh work dir; hash campaign.json, jobs/<id>/best.mid, the projection of jobs/<id>/result.json without `wallSeconds` and of checkpoint.json without `sessions`, `integritySha256` and each completed entry's `wallSeconds` (canonical `Json::dump()`); "10 entries: campaign.json, 4 x best.mid, 4 x result projection, 1 checkpoint projection"; print `PIN <label> <sha>` lines, compare with pins and print the differing label
- [X] T003 [US2] Register `core.r7_campaign_identity` in tests/core/CMakeLists.txt (mg_core_tests runner, PASS_REGULAR_EXPRESSION `r7_campaign_identity_check: OK`, TIMEOUT 600)
- [X] T004 [US2] Run the check on the base build (campaign.cpp unchanged), record the 10 printed hashes as the pins in the test source

## Phase 3: User Story 1 - the seam (P1)

- [X] T005 [US1] Write include/midigenesis/core/platform.h (namespace mg::platform: traits `kWindows`, `kPlatformName`, `kExecutableSuffix`, `kTextNewline`, `kCaseInsensitiveFileNames`; `toTextNewlines`, `getEnv`, `setEnv`, `unsetEnv`, `suppressErrorDialogs`, `errorDialogsSuppressed`, `utcCalendar`, `CpuTimes processCpuTimes()`, `quoteArgument`, `runShellPipe`, `CommandOptions`, `CommandResult runCommand`); the only `_WIN32` test of the seam
- [X] T006 [P] [US1] Write src/platform/platform.cpp (portable: `toTextNewlines`, `runCommand` with unique temp files for stdin and stderr, working directory switched and restored; exitCode -1 on any failure, FR-009)
- [X] T007 [P] [US1] Write src/platform/platform_windows.cpp per the contract (`_wdupenv_s`, `_wputenv_s`, `SetErrorMode`/`GetErrorMode`, `gmtime_s`, `GetProcessTimes` with source `GetProcessTimes` / `GetProcessTimes failed`, quoting refusing NUL CR LF `"` `%`, `_wpopen` of the outer-quoted UTF-16 command in binary mode, WTF-8 decoder keeping lone surrogates)
- [X] T008 [P] [US1] Write src/platform/platform_posix.cpp per the contract (`getenv`/`setenv`/`unsetenv`, no-op error mode, `gmtime_r`, `getrusage(RUSAGE_SELF)` with source `getrusage` / `getrusage failed`, single-quote quoting, `popen`/`pclose` with `WIFEXITED`/`WEXITSTATUS`)
- [X] T009 [US1] Add the `mg_platform` target to src/CMakeLists.txt (if(WIN32) picks the implementation file, PUBLIC include dir, mg_apply_flags, `-ffp-contract=off` when not MSVC) and link it PUBLIC from mg_core
- [X] T010 [US1] Write tests/core_standalone/r7_platform_seam_check.cpp (traits per platform, newline conversion, env round trip with non-ASCII UTF-8 and unset, error-mode state after suppression, utcCalendar of a fixed time, CPU times non-negative with the platform source, quoting refusals, runCommand of the test program itself in a child mode: stdout, stderr, stdin and exit code, unquotable argument returns -1) and register `core.r7_platform_seam` in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - the campaign on the seam (P1)

- [X] T011 [US2] Move src/evolution/campaign.cpp onto the seam (`utcCalendar`, `processCpuTimes`; remove `<windows.h>` and the three `_WIN32` blocks); update the comment in include/midigenesis/evolution/campaign.h
- [X] T012 [US2] Rebuild and run `core.r7_campaign_identity` (all 10 pins equal) and `grep -rn _WIN32 src/evolution` (no match)

## Phase 5: User Story 3 - Qt-free (P2)

- [X] T013 [US3] Re-configure (mg_assert_qt_free passes) and run `governance.qt_free_core`

## Phase 6: Polish

- [X] T014 Linux: compile mg_platform and r7_platform_seam_check from this commit with GCC in a separate build dir when WSL has a toolchain; otherwise record "not run: no GCC/CMake in WSL" in the report
- [X] T015 Run the feature tests plus the core.* and governance/docs suites through the build token; commit

## Dependencies

T001 -> T002..T004 (pins) -> T011. T005 -> T006/T007/T008 (parallel) -> T009 -> T010. T009 + T004 -> T011 -> T012 -> T013 -> T014/T015.
MVP: US1 + US2 (both P1).
