# Implementation Plan: The seam table shows the cadence of each section end

**Branch**: `feat/g-checks-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3083-mg-3083-bundled-rr21-0005/spec.md`

## Summary

Each boundary row of `studio lab seam-table` gets `bar` and `cadence`. `cadence` holds the cadence type, or `undefined` when the type
is missing or `none`. A CLI test runs the command on a plan with every note written out.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core; the seam report (MG-756) already holds bar and cadence type

**Storage**: N/A

**Testing**: CTest `cli.seam_table_section_ends`, and the MG-921 tests

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application plus CLI

**Performance Goals**: no added passes over the song

**Constraints**: `mg.seam_table/1` only gains fields; no recorded field changes; frozen seam code is not edited

**Scale/Scope**: two fields, one plan, one test

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: Qt-free, no randomness added. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: no export change. PASS.
- **V Proportionate, honest verification**: the planted fault skips the step. PASS.
- **VI No unsupported claims**: a missing cadence is called undefined, not "none". PASS.
- **VII Privacy**: file name only, as before. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3083-mg-3083-bundled-rr21-0005/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/section-end-row.md
|-- checklists/requirements.md, checklists/seams.md
`-- evidence/results.md   (written when the tests have run)
```

### Source Code (repository root)

```text
src/analysis/seam_table.cpp                                 the two fields
include/midigenesis/analysis/seam_table.h                   their description
src/cli/studio/studio_lab_seam_table.cpp                    output schema text
tests/cli/studio/analyze_outputs/section_ends.mgl           the written plan
tests/cli/studio/analyze_outputs/seam_section_ends.cmake    the CLI test
tests/cli/studio/analyze_outputs/analysis_outputs.cmake     registration
tests/resources/generated/reference/                        regenerated where the command text appears
```

**Structure Decision**: beside the MG-921 tests of the same command.
