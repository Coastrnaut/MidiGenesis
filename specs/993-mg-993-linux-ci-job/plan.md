# Implementation Plan: Linux CI job, no-registered-inputs guard, Linux build docs and Track B runbook

**Branch**: `feat/mg-992-993-linux-ci` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/993-mg-993-linux-ci-job/spec.md`

## Summary

A new workflow `.github/workflows/linux-ci.yml` (windows-ci.yml untouched) runs one job on GitHub-hosted
`ubuntu-latest`: checkout (full history), apt packages inside the job, Qt 6.8.3 `linux_gcc_64` through
`jurplel/install-qt-action@v4` (cached), compiler cache only when `sccache` is already on PATH, configure
`linux-gcc`, build `linux-gcc-release`, a determinism step (`core.r7_note_identity` and the two portable-source scans),
a windows_only skip report (the MG-992 registry file and `ctest -N -L windows_only`), the rest of the Release suite
offscreen, and the test logs as an artifact. Two new mg_repo_check subcommands with CMake drivers: `linux-dev-only`
(CTest `governance.r7_linux_dev_only`) and `track-b-runbook` (CTest `docs.r7_track_b_runbook`), each with planted
self-test cases. Docs: a Linux section in docs/guides/build.md and the new
docs/lab/engineering/rounds/round7/track-b-runbook.md.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake 3.25+ script mode, GitHub Actions YAML

**Primary Dependencies**: mg_repo_check helpers (file walk, markdown links, reporter); on CI: ubuntu-latest, apt,
jurplel/install-qt-action@v4, actions/checkout@v4, actions/upload-artifact@v4 (the actions windows-ci already uses)

**Storage**: files only

**Testing**: CTest; planted self-tests; full Release suite on Windows; the Linux job on GitHub after merge

**Target Platform**: Windows x64 (checks verified here); Linux x64 GCC on ubuntu-latest (job first run after merge)

**Project Type**: CI and repository tooling of a native desktop application

**Performance Goals**: each new CTest test under 30 s on the development host; the Linux job within 180 minutes

**Constraints**: windows-ci.yml byte-unchanged; no paid or self-hosted runner, no secrets; no download in the build
itself; Python not used by the new checks or the job steps; the guard never walks out/ (the file walk prunes build,
out and .claude below the root); the runbook links reproduction-rules.md without editing it

**Scale/Scope**: 1 workflow, 2 subcommands, 2 drivers, 2 CTest tests, 2 docs

## Constitution Check

- I Native Windows toolchain: Windows remains the record platform; the Linux job is additive (owner amendment
  2026-12-06). PASS
- II Offline default: the product build downloads nothing; CI-side installation happens only in the hosted job. PASS
- V Evidence-backed: planted negatives for both checks; the Linux job's result is evidence after merge. PASS
- VI Honest quality: no continue-on-error; Linux unverified until the lead confirms the first run. PASS
- VII Provenance/privacy: no secrets; the guard keeps registered inputs and the private results repository out of CI. PASS
- Tooling rule: C++ subcommands and CMake drivers. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/993-mg-993-linux-ci-job/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/linux-dev-only.md, contracts/track-b-runbook.md, contracts/linux-ci-job.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
.github/workflows/linux-ci.yml                           # new
tools/repo_check/checks/linux_dev_only.cpp               # new subcommand linux-dev-only
tools/repo_check/checks/track_b_runbook.cpp              # new subcommand track-b-runbook
tests/governance/r7/linux_dev_only_test.cmake            # driver
tests/governance/r7/track_b_runbook_test.cmake           # driver
tests/governance/CMakeLists.txt                          # registers both tests
docs/guides/build.md                                     # Linux section
docs/lab/engineering/rounds/round7/track-b-runbook.md    # new runbook
```

## Complexity Tracking

No violations.
