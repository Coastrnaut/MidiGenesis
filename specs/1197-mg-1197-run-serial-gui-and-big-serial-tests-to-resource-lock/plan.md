# Implementation Plan: MG-1197 RUN_SERIAL GUI and big serial tests to RESOURCE_LOCK

**Branch**: `round8/mg-1197-serial-locks` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1197-mg-1197-run-serial-gui-and-big-serial-tests-to-resource-lock/spec.md`

## Summary

Replace RUN_SERIAL with RESOURCE_LOCK `qt-offscreen` on the 96 studio-window tests listed in
[evidence/move1-tests.txt](evidence/move1-tests.txt), at each CMake site where the property is set, with the reason in a
comment. The three big serial tests stay RUN_SERIAL with their reasons written (spec decision table). Prove with a
before/after property listing, 20 repetitions at `-j 24`, a neighbour run, governance/docs and build.tier*.

## Technical Context

**Language/Version**: CMake 3.28+ test properties (no C++ change except source comments naming the lock)
**Primary Dependencies**: CTest (RUN_SERIAL, RESOURCE_LOCK), the agent-ninja-release presets, cmake/build_token.cmake
**Storage**: N/A
**Testing**: ctest `--show-only=json-v1` before/after diff; `--repeat until-fail:20 -j 24`; `^(governance|docs)\.`; `build.tier`
**Target Platform**: Windows x64 (record), Linux and macOS registrations unchanged apart from the same property
**Project Type**: test-suite configuration
**Performance Goals**: serial count 172 -> 76; serial wall reduced by the moved tests' cost-data sum
**Constraints**: test names, commands, labels, timeouts, environments unchanged; no product change; Windows outputs byte-identical
**Scale/Scope**: 96 tests in 21 CMake files; 3 tests examined and kept

## Constitution Check

- I Native toolchains: CMake only, no new tool. PASS.
- II Qt-free core: no change to mg_core or its link. PASS.
- V Test-first, evidence-backed: before/after listings and repetition logs stored in evidence/. PASS.
- VI Honest measurement: serial wall is a cost-data sum, reported as such, not a measured gate time. PASS.
- Workflow: one scoped commit per step, no attribution. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1197-mg-1197-run-serial-gui-and-big-serial-tests-to-resource-lock/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/test-properties.md
├── checklists/
└── evidence/ (move1-tests.txt, serial-before/after, props diff, proof logs summary)
```

### Source Code (repository root)

```text
tests/qt/CMakeLists.txt, tests/shell.cmake, tests/round4_workspace.cmake, tests/round4_online.cmake,
tests/round4_docs.cmake, tests/round4_ai_song.cmake, tests/round4_ai_flow.cmake, tests/composer.cmake,
tests/composer_controls.cmake, tests/candidate_comparison.cmake, tests/round5_refused_plan.cmake,
tests/agent_controls.cmake, tests/usability.cmake, tests/workspace_saving.cmake,
tests/r7/linux_qt/linux_qt.cmake, tests/r6/end_user_paths/end_user_paths.cmake,
tests/repo_check/batches/r6-268.cmake, tests/repo_check/batches/r6-271.cmake,
tests/r6/operator/client/client.cmake (comment only), tests/r6/experiments.cmake (comment only),
tests/gui/test_accessible_naming.cpp, test_focus_traversal.cpp, test_keyboard_action_map.cpp (header comments only)
```

**Structure Decision**: edit each existing site in place (reasons stay beside the registration); no central list in
CMake, so registrations stay readable where they are.

## Complexity Tracking

None.
