# Implementation Plan: The gate runs the pinned commit's own gate script

**Branch**: `feat/g-build-prov` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`cmake/gate.cmake` pins the worktree first, then starts the worktree's own `cmake/gate.cmake` with the original options plus
`-DGATE_SCRIPT_PINNED=ON`, and returns its exit code. The manifest's `build` block gains `gate_script_sha256`.
`mg_repo_check gate-evidence` refuses new manifests without it.

## Technical Context

**Language/Version**: CMake script (3.25 or later), C++20 for the evidence check

**Primary Dependencies**: git; none new

**Storage**: the gate manifest (JSON), one added field

**Testing**: CTest `governance.gate_pinned_script` (planted repositories) and the self-test of `governance.gate_evidence_negative`

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: build tooling

**Performance Goals**: under 2 s added to a gate run

**Constraints**: no real gate, worktree or token folder in tests; standard CMake only

**Scale/Scope**: one script, one checker source, two tests, one guide paragraph

## Constitution Check

- I (native toolchains): no change. Pass.
- V (proportionate, honest verification): strengthens the link between evidence and commit. Pass.
- Workflow: full Spec Kit folder; no destructive git operation (the existing refusal for a changed worktree stays). Pass.

Checked again after the design: no violation.

## Project Structure

```text
specs/1285-mg-1285-gate-runs-pinned-commit-gate-cmake/   spec, plan, research, data-model, contracts/, quickstart, tasks
cmake/gate.cmake                                         pin, hand over, guard, hash
tools/repo_check/checks/gate_evidence.cpp                the evidence rule and its self-test cases
tests/governance/gate_pinned_script_test.cmake           planted repositories
tests/governance/CMakeLists.txt, tests/gate_scope.cmake   registration and gate scope
tests/r6/end_user_paths/honesty-reasons.json             reviewed reason for the new driver
docs/guides/build.md                                     how a pinned gate runs
```

**Structure Decision**: the change stays in the existing gate script and checker; one new test script.

## Complexity Tracking

None.
