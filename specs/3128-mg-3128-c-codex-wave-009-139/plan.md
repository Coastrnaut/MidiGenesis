# Implementation Plan: A modest control change with the same seed changes the intended track

**Branch**: `feat/g-checks-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3128-mg-3128-c-codex-wave-009-139/spec.md`

## Summary

One CLI test compiles a three-track plan with `midigenesis mgl compile --seed 11`, changes one control per run, reads the MIDI files
with the independent reader `mg_oracle_smf --tuples` and compares the tracks. No product change is expected.

## Technical Context

**Language/Version**: CMake test script; the product is C++20

**Primary Dependencies**: `midigenesis mgl compile`, `mg_oracle_smf`

**Storage**: N/A

**Testing**: CTest `cli.control_change_same_seed`

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application plus CLI

**Performance Goals**: a few seconds

**Constraints**: no change of seeded output

**Scale/Scope**: one plan, three changes, one script

## Constitution Check

- **I Native toolchains**: CMake script. PASS.
- **II Local-first, deterministic core**: proves determinism by seed. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: reads the exported file. PASS.
- **V Proportionate, honest verification**: a planted pair in the test and a planted product fault. PASS.
- **VI No unsupported claims**: notes only; no claim about sound. PASS.
- **VII Privacy**: written test plan. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3128-mg-3128-c-codex-wave-009-139/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- checklists/requirements.md, checklists/control.md
`-- evidence/results.md   (written when the tests have run)
```

### Source Code (repository root)

```text
tests/cli/control_change/plan.mgl
tests/cli/control_change/control_change.cmake
tests/cli/CMakeLists.txt
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

**Structure Decision**: a folder of its own beside the other CLI tests.
