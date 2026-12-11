# Implementation Plan: No-Python policy test, narrow exceptions and Python build coupling retired

**Branch**: `specs/r8-next` (spec folder `specs/1084-mg-1084-no-python-policy-retirement`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1084-mg-1084-no-python-policy-retirement/spec.md`

## Summary

Add a `python-policy` subcommand to the repository check (R1) that reads the tracked-file list, the build's test
listing and one exception file, and fails on any Python file outside `.specify/`, `tools/daw/ableton/` and listed
historical spec files, on any test that runs a Python interpreter, and on unapproved, stale or changed exceptions
(R2). Register it with a planted self-test. Once it passes on the tree (after MG-1083, MG-1085 and research's F36
retirement), remove the Python package lookup, the interpreter variable, the bytecode setter and the CI Python steps
(R3), and write a retirement record (R4).

## Technical Context

**Language/Version**: C++20 (`tools/repo_check`), CMake 3.28 scripts, GitHub Actions YAML

**Primary Dependencies**: MG-1082 (`python-census`, `governance.r8_python_census`), MG-1083, MG-1048, MG-1050, MG-1085; research F36 retirement; MG-1020 (Ableton path)

**Storage**: `tests/governance/r8/python_exceptions.tsv`; `tests/governance/r8/python_retirement.tsv`; fixtures under `tests/governance/fixtures/no_python/`

**Testing**: `governance.r8_no_python`, `governance.r8_no_python_selftest`; targeted `^(governance|docs)\.`; a configure with Python removed from PATH

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: governance check plus build-file retirement

**Performance Goals**: check runs in under 10 s on the tracked tree

**Constraints**: check runs without Python, offline, tracked tree only, holdout never walked; no edit of gated specs, `.autonomy/`, repath.cpp or frozen records; shared-file order S5 (root CMakeLists.txt last after MG-1081) and S7 (test layout last after MG-1083)

**Scale/Scope**: about 300 tracked Python files today (0 outside allowed places at the end); 3 `find_package` lines; 40 test CMake files naming the interpreter; 3 CI workflows

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | removes the last Python build coupling; Spec Kit stays the named exception |
| II Deterministic core | PASS | no product code change |
| V Test-first evidence | PASS | policy and planted self-test registered before any coupling is removed |
| VII Provenance | PASS | retirement record names last commit of every removed line; spec folders and frozen records untouched |

## Project Structure

```text
specs/1084-mg-1084-no-python-policy-retirement/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/python-policy.md
└── tasks.md

tools/repo_check/checks/python_policy.cpp        (new subcommand)
tests/governance/r8/python_exceptions.tsv        (new)
tests/governance/r8/python_retirement.tsv        (new)
tests/governance/fixtures/no_python/             (planted cases)
tests/governance/CMakeLists.txt                  (registration; Python lookup removed)
tests/core/CMakeLists.txt, tests/mcp/CMakeLists.txt, tests/**/*.cmake (Python lines removed)
CMakeLists.txt                                   (bytecode setter removed)
.github/workflows/{windows,linux,macos}-ci.yml   (setup-python removed)
```

**Structure Decision**: one subcommand beside MG-1082's census; one exception file; retirement in one later commit.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/python-policy.md](contracts/python-policy.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
