# Implementation Plan: MG-965 reconciliation and thin wrapper replacement

**Branch**: `round8/mg-1081-1085-realrun` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1082-mg-1082-mg-965-reconciliation-thin-wrapper/spec.md`

## Summary

One new read-only `mg_repo_check` subcommand, `python-census`, checks three committed engineering data files against the
tracked tree: the per-script Python census (`tests/governance/r8/python_census.tsv`), the MG-965 reconciliation record
(`tests/governance/r8/mg965_reconciliation.tsv`) and the class/successor columns added to the Round 7 thin-wrapper
retention list (`tests/governance/r7/thin_wrappers_retained.txt`). It reports the named defects of FR-004 and a planted
self-test proves each one. The Paper v1 statistics comparison is a one-off finding report in this spec folder. No Python
file is deleted (clarification 4).

## Technical Context

**Language/Version**: C++20 (mg_repo_check, Qt-free, standard library + mg_core JSON), CMake 3.25 registration
**Primary Dependencies**: mg_repo_check helpers (listFiles, readText, splitLines, TempTree/runCaptured self-test kit)
**Storage**: three tab-separated / line files in the repository
**Testing**: CTest `governance.r8_python_census` and `governance.r8_python_census_selftest` through `mg_add_repo_check`
(batch file `tests/repo_check/batches/r8-g18.cmake`, globbed, so no shared registration list is edited); targeted
`governance.r7_thin_wrappers` must still pass after its retention list gains columns
**Target Platform**: Windows x64 (record), Linux/macOS dev; no platform-specific code
**Project Type**: repository tooling (governance check)
**Performance Goals**: under 5 s on the real tree (about 272 Python files, a text scan of the tracked files for consumers)
**Constraints**: offline, no process start, no Python, never reads out/ or the holdout (the file list comes from the
CTest driver's git listing); research-owned files and gated specs read only
**Scale/Scope**: about 272 census rows, 5 reconciliation rows, 10 retention rows

## Constitution Check

- Principle I (Windows primary, portable tooling): C++ and CMake only; PASS.
- Qt-free core: the check links only the Qt-free repo_check library; PASS.
- Offline default / privacy: no network, no provider, no key; PASS.
- Evidence preservation: no frozen record, registration, deviation file, gated spec or Paper v1 file changes (FR-010);
  PASS.
- Python rule (CLAUDE.md Round 7/8): no Python added; the one-off Paper v1 comparison runs the existing research script
  read-only with `python -I` and records the output; it is not a build or test step; PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1082-mg-1082-mg-965-reconciliation-thin-wrapper/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/python-census.md
└── evidence/paper-v1-comparison.md   # one-off finding report (US4)
```

### Source Code (repository root)

```text
tools/repo_check/checks/python_census.cpp      # new subcommand + planted self-test
tests/governance/r8/python_census.tsv          # census (FR-003)
tests/governance/r8/mg965_reconciliation.tsv   # reconciliation record (FR-001)
tests/governance/r7/thin_wrappers_retained.txt # gains "class=pending successor=MG-xxxx" in each reason (FR-006)
tests/repo_check/batches/r8-g18.cmake          # CTest registrations
```

**Structure Decision**: a repo_check subcommand (the established home of read-only governance checks with planted
self-tests) rather than a cmake -P script, because the consumer scan and hashing need the shared C++ helpers.

## Complexity Tracking

None.
