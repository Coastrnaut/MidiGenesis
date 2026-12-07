# Implementation Plan: Portable tests (core, cli, research, governance, repo_check and ledger)

**Branch**: `feat/mg-992-993-linux-ci` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/992-mg-992-portable-tests-part-1/spec.md`

## Summary

One Windows-only registry (`tests/windows_only.cmake`, included last by tests/CMakeLists.txt) calls the helper
`mg_windows_only_tests(REASON <text> TESTS <names...>)` from `tests/cmake/MidiGenesisWindowsOnly.cmake`. The helper
adds the `windows_only` label and the `MG_SKIP_REASON` property on every platform, sets `DISABLED TRUE` off Windows
only, and writes `<build>/windows_only/registry.tsv` (name, reason). A new `mg_repo_check windows-only-labels`
subcommand checks the configured CTest listing against the rules of FR-005; its self-test holds the five planted
cases of FR-006. A CMake driver (`tests/governance/r7/windows_only_labels_test.cmake`) writes the listing with
`ctest --show-only=json-v1`, runs the check for the build platform and runs the check's self-test; CTest name
`governance.r7_windows_only_labels`. The non-Windows branches of the two known fake-pass scripts print
`SKIPPED (windows_only): <reason>` (FR-008a). Windows commands, pass conditions and outcomes are unchanged.

## Technical Context

**Language/Version**: C++20 (mg_repo_check, Qt-free), CMake 3.25+ script mode

**Primary Dependencies**: mg_core's Qt-free JSON reader (through the repo_check helpers); CTest's `--show-only=json-v1`

**Storage**: files only: the registry file, `<build>/windows_only/registry.tsv`, the driver's listing under the build tree

**Testing**: CTest; the check's own `--self-test` planted cases; full Release suite on Windows

**Target Platform**: Windows x64 (record, verified here); Linux x64 GCC (first exercised by the MG-993 CI job)

**Project Type**: build and test tooling of a native desktop application

**Performance Goals**: the governance test finishes in under 60 s (one ctest listing, one check run, one self-test)

**Constraints**: Windows test count changes only by the new test; no existing command, pass expression, timeout, serial
flag or working directory changes; no Python; no read of registered inputs, out/r6-holdout or its backup

**Scale/Scope**: about 1,785 configured tests; first registry 3 entries (DPAPI transcript, job runner, ledger start
failure); 6 test areas inspected

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native Windows toolchain: Windows stays the platform of record; the Linux second platform is the owner amendment
  of 2026-12-06 (CLAUDE.md). PASS
- II Local-first, deterministic core: no core code changes; no network. PASS
- V Test-first, evidence-backed: the check ships with planted negatives in its self-test and a CTest test. PASS
- VI Honest quality: the feature removes fake passes off Windows and labels skips with reasons; Linux results are
  stated as unverified until the CI job runs. PASS
- Tooling rule (C++ and CMake only): the check is an mg_repo_check subcommand with a CMake driver. PASS
- Qt-free core: untouched. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/992-mg-992-portable-tests-part-1/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/windows-only-labels.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/cmake/MidiGenesisWindowsOnly.cmake     # helper mg_windows_only_tests (new)
tests/windows_only.cmake                     # the registry (new), included last by tests/CMakeLists.txt
tests/CMakeLists.txt                         # one include line at the end
tests/governance/r7/windows_only_labels_test.cmake   # CMake driver (new)
tests/governance/CMakeLists.txt              # registers governance.r7_windows_only_labels
tools/repo_check/checks/windows_only_labels.cpp      # mg_repo_check windows-only-labels (new)
tests/governance/job_run_test.cmake          # non-Windows branch: SKIPPED line, no pass line
tests/ledger_cpp/bind_start_failure.cmake    # non-Windows branch: SKIPPED line, no pass line
```

**Structure Decision**: the registry lives in tests/ (beside the per-area lists) so every area can add an entry without
touching the helper; the check lives with the other repository checks.

## Complexity Tracking

No constitution violations.
