# Implementation Plan: MG-2780 the separate macOS CI workflow (extends MG-993)

**Branch**: `feat/r7-g113-build` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2780-mg-2780-extends-mg-993-linux-ci-job-on-dev-fixtures-the-no-registere/spec.md`

## Summary

One CMake script, `tests/governance/portability/ci_workflow_separation_test.cmake`, run with `-DPART=ac01` (the macOS
side) and `-DPART=ac03` (the other side). It copies `.github/workflows/` into a scratch tree, writes the planted copies
there by plain text edits, requires each to be refused, then judges the real folder. The YAML is read line by line:
top-level `name:`, the `jobs:` block, each two-space job key, its `runs-on:` label, its `uses: ./.github/workflows/`
calls and whether its non-comment lines contain the word `cmake` or `ctest`. Registered as `backlog.r8_507.ac01` and
`backlog.r8_507.ac03`. AC-2 and AC-4 are not built (spec Scope).

## Technical Context

**Language/Version**: CMake 3.25+ script mode
**Primary Dependencies**: none
**Storage**: reads `.github/workflows/*.yml|*.yaml`; writes only under WORK
**Testing**: CTest, PASS_REGULAR_EXPRESSION on the OK line, FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `
**Target Platform**: every host (build-independent)
**Project Type**: repository governance check
**Performance Goals**: under 10 s per part (three files of 300-700 lines)
**Constraints**: first line `cmake_minimum_required(VERSION 3.25)`; no `.github/` edit; no download
**Scale/Scope**: 3 workflow files, 4 jobs in macos-ci; 4 planted trees for ac01, 3 for ac03

## Constitution Check

- I Native toolchains: Windows stays the platform of record; CI files unchanged. PASS
- II Offline: no network, no download. PASS
- V Honest verification: planted trees prove each part can fail. PASS
- Workflow: rule-8 id, full Spec Kit; deferred ACs named with a proposed split (no silent drop). PASS

Post-design: unchanged, PASS.

## Project Structure

```text
specs/2780-.../  spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
tests/governance/portability/ci_workflow_separation_test.cmake    # new
tests/governance/CMakeLists.txt                                   # 2 tests registered
tests/r6/end_user_paths/honesty-reasons.json                      # one reason entry (governance.r6_test_honesty)
tests/governance/gate_core_step/core-step-dropped-tests.tsv       # 2 rows (governance.gate_core_step_dropped_list)
```

**Structure Decision**: beside the MG-993 check `linux_dev_only_test.cmake` and the MG-2778 preset check.

## Complexity Tracking

None.
