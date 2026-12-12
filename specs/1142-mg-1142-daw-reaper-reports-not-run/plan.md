# Implementation Plan: MG-1142 DAW report checks report not_run without evidence

**Branch**: `feat/mg-1136-1142-kit-daw` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`mg_repo_check daw-reaper-reports` and `daw-ableton-reports` print NOT RUN and exit 77 when the run root is missing
(and, for Ableton, when no checked run has Live reports). `cmake/RepoCheckDriver.cmake` passes exit 77 through with
`cmake_language(EXIT 77)`; `mg_add_repo_check` gains `SKIP_RETURN_CODE <n>`; both DAW registrations in
`tests/repo_check/batches/r6-280.cmake` add `SKIP_RETURN_CODE 77`. A new governance test `governance.r8_repo_check_skip`
(batch file `tests/repo_check/batches/r8-mg1142.cmake`, script `tests/governance/r8/repo_check_skip.cmake`) proves
the driver pass-through with a hand-written CTest folder, the registrations through `ctest --show-only=json-v1`, a
planted registration without the skip code, and (evidence absent only) that CTest reports both DAW tests Not Run.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake 3.29+ script mode for the exit pass-through
**Primary Dependencies**: mg_repo_check, CTest
**Testing**: `governance.r6_repo_check_helpers` (self-tests of both checks), new `governance.r8_repo_check_skip`,
`governance.daw_reaper_reports`, `governance.daw_ableton_reports`, `governance.r6_repo_check_batch_parity`
**Target Platform**: Windows x64, Linux, macOS (portable CMake: no cmd or PowerShell)
**Project Type**: repository tooling
**Constraints**: no other check changes behaviour (the skip code is opt-in); registration names and subcommands unchanged
**Scale/Scope**: 4 source files, 1 new batch file, 1 new script

## Constitution Check

- Tooling is C++/CMake, portable: PASS (CMake script only, no shell).
- Test honesty (no pass without evidence): PASS, this is the feature's purpose.
- Qt-free core untouched: PASS.

## Project Structure

```text
tools/repo_check/checks/daw_reports.cpp     # NOT RUN paths + self-tests
cmake/RepoCheckDriver.cmake                 # exit 77 pass-through
cmake/MidiGenesisRepoCheck.cmake            # SKIP_RETURN_CODE argument
tests/repo_check/batches/r6-280.cmake       # both DAW registrations: SKIP_RETURN_CODE 77
tests/repo_check/batches/r8-mg1142.cmake    # new: governance.r8_repo_check_skip
tests/governance/r8/repo_check_skip.cmake   # new: the planted checks D2, D3, D5
```

## Complexity Tracking

None.
