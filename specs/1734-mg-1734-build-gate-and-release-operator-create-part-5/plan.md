# Implementation Plan: Packaged studio and CLI start smoke (MG-1734)

**Branch**: `feat/g-build-acnames` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1734-mg-1734-build-gate-and-release-operator-create-part-5/spec.md`

## Summary

Add CTest `backlog.cap_0270.ac05_packaged_start_smoke`: a `cmake -P` driver that plants the synthetic package of the
existing package-check fixture, copies the test stand-in over every program of the launch plan, and proves (1) the plan
with the GUI included lists the CLI `--version` and the studio `--smoke-test`, both expecting 0, and drops the studio
with `--no-gui`; (2) the clean-PATH launch from a zip of the package exits 0 and the stand-in's start log shows both
starts with a three-entry search path led by the package bin, while Qt variables and `CMAKE_PREFIX_PATH` were set in the
caller; (3) a planted loader error (studio stand-in exit 0xC0000135) and a planted CLI `--version` failure each make the
check exit 1 with a FAIL line naming the start. No product code or gate behaviour changes.

## Technical Context

**Language/Version**: CMake 3.25+ script mode; C++20 for the one-line stand-in change
**Primary Dependencies**: existing targets `mg_repo_check` (check-package) and `mg_package_standin`; `cmake/check_package.cmake`; `cmake/qt_attribution.cmake`
**Storage**: files under the test's work folder in the build tree only
**Testing**: CTest, pass line `packaged start smoke: OK`, FATAL_ERROR on any problem (non-zero exit)
**Target Platform**: Windows x64 (Windows-only registry, as `governance.r6_install_without_python`)
**Project Type**: test of the release tooling
**Performance Goals**: under 2 minutes (SC-003); the stand-in exits at once
**Constraints**: offline, no live model or provider call, no real Qt program started, no window
**Scale/Scope**: one driver (about 150 lines), one CMake registration, one stand-in option, three list rows

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | CMake and C++ only, no Python, no new language | pass |
| II Offline, Qt-free core | no network; mg_core untouched; stand-in is standard C++ | pass |
| III Modular engines | no engine change | pass |
| IV MIDI correctness | not affected | n/a |
| V Proportionate, honest verification | planted package proves the check's coverage and failure path; the real launch stays in the gate zip-check and CI (stated, not claimed by this test); test-honesty entry added for the new pass-pattern script | pass |
| VI No unsupported claims | the test claims the check's behaviour, not that a real package starts | pass |
| VII Provenance, license | fixture is synthetic; no copied content | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/1734-mg-1734-build-gate-and-release-operator-create-part-5/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/packaged-start-smoke.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake   # new driver
tests/repo_check/drivers/package_standin.cpp                   # optional MG_STANDIN_FAIL_CODE (default 3)
tests/repo_check/batches/r6-281.cmake                          # add_test registration
tests/windows_only.cmake                                       # Windows-only entry with reason
tests/governance/gate_core_step/core-step-dropped-tests.tsv    # dropped-list row (sorted)
tests/r6/end_user_paths/honesty-reasons.json                   # reviewed pass-pattern entry
```

**Structure Decision**: the test sits beside the existing package install check, which owns the same targets and
fixture, so no new target or fixture is needed.

## Complexity Tracking

None.
