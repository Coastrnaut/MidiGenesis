# Implementation Plan: MG-1201 core test step narrowed to Qt-free-sensitive tests

> **Amendment 001 (2026-12-11, lead decision, build engineer review):** the core filter also keeps
> `^cli\.(version|r6_version_json|reproduce)$` (qt=false build-provenance checks on a real Qt-free binary); 443 dropped,
> 635 run in the core step. See [amendments/001.md](amendments/001.md); it supersedes the filter and counts below.

> **Amendment 002 (2026-12-11, lead decision; build engineer):** the keeps are cli.version and cli.reproduce only,
> filter `^(core|unit|regression|policy|perf)\.|^cli\.(version|reproduce)$`, 444 dropped; new core.version_json_qt_flag.
> See [amendments/002.md](amendments/002.md); it supersedes amendment 001 where they differ.

> **Amendment 003 (2026-12-12, lead correction):** 40 core-tree tests missing from the dropped list are added (484
> dropped; filter, keeps and check unchanged). See [amendments/003.md](amendments/003.md).

**Branch**: `feat/mg-1201-core-step-narrow` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

The gate's core-test-release step runs the core test preset with the include pattern
`^(core|unit|regression|policy|perf)\.`. Before it runs, the gate lists the core inventory, writes the tests that run
and the dropped tests into the run folder, and fails the step when a dropped test is not in the test-release
inventory. A committed list of the dropped tests (446 at this revision) is held to the filter by two CTests: one in the
full build (filter, format, presence in the Release suite) and one registered only in the Qt-free build, which runs
inside the narrowed step and compares the build's own dropped tests with the list.

## Technical Context

**Language/Version**: CMake 3.25+ script mode (gate runner and the check); no C++ change.
**Primary Dependencies**: ctest (`-N` listings), the existing gate runner cmake/gate.cmake.
**Storage**: docs/lab/engineering/gates/core-step-dropped-tests.tsv (tab-separated, LF).
**Testing**: CTest governance.gate_core_step_dropped_list, governance.gate_core_step_dropped_list_selftest,
core.gate_core_step_dropped_list (Qt-free build only), governance.r6_gate_workflow_manifest_equal (commands fixture).
**Target Platform**: Windows x64 (record); Linux/macOS families use the same filter.
**Project Type**: build and gate tooling.
**Performance Goals**: core test step from 1078 to 632 tests (plan row 5b: about 1.5-2 min less gate wall time).
**Constraints**: portable CMake only in gate.cmake (no shell or OS calls); core test preset, CI workflows,
governance.qt_free_core and the mg_core link check unchanged; agents never configure the core presets (B6).
**Scale/Scope**: about 2400 registered tests; one list of 446 names.

## Constitution Check

- I Native toolchains: CMake/CTest only; Windows remains the record. PASS.
- II Offline, deterministic core: no core code touched; Qt-free guards unchanged (FR-009). PASS.
- III Modular engines: n/a (tooling). PASS.
- IV MIDI correctness: no MIDI path changes. PASS.
- V Test-first, evidence: planted self-test cases (FR-008) written with the check; the commands fixture updated with the
  gate change; targeted tests run. PASS.
- VI Honest quality: the time saving is an estimate, measured on the next gate, not claimed (SC-005); the list's
  source and its validation against the MG-769 core log are recorded (research.md). PASS.
- VII Provenance and license: no third-party content. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1201-mg-1201-core-test-step-narrow/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/gate-core-step.md
├── checklists/
└── evidence/            core-inventory-derivation.md (how the list was derived and validated), targeted-tests.md
```

### Source Code (repository root)

```text
cmake/gate.cmake                                    core filter, -R on core-test-release, inventory/dropped files
docs/lab/engineering/gates/core-step-dropped-tests.tsv   the dropped list
tools/repo_check/checks/gate_evidence.cpp          verify narrows a list by a step's -R pattern (FR-012)
tests/governance/gate_core_step/dropped_list.cmake  check (MODE=release|core|selftest)
tests/governance/gate_core_step/gate_core_step.cmake registrations (one include line in tests/CMakeLists.txt)
tests/governance/gate_core_step/planted/            self-test fixtures
tests/r6/gate_workflow/fixtures/default-step-commands.txt (+ README)  recorded core-test-release command
tests/test-audit.tsv                                 rows for the two new release-config tests
```

**Structure Decision**: the check lives in its own folder with its own include file, so no shared registration list
grows beyond one include line.

## Complexity Tracking

None.
