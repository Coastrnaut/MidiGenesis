# Implementation Plan: A renamed lab output field fails its reader's contract test

**Branch**: `feat/g-lab-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One tab-separated list holds what the recorded analyses read from the lab outputs. One small test program makes the outputs
in process with the current product, checks every row, then renames every listed field in turn and expects a refusal.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: `mg::studio::run` (the studio commands in process), `mg::Json`
**Storage**: `tests/cli/studio/lab/contracts/lab-outputs.tsv` (read only)
**Testing**: `backlog.cap_0511d.ac01_contract_test_refuses_renamed_field`
**Target Platform**: Windows, Linux, macOS; the Qt-free core build registers it too
**Project Type**: test program
**Performance Goals**: under 60 s; two songs are compiled and ranked
**Constraints**: no change under src/ or tools/; development fixtures only; offline
**Scale/Scope**: 4 outputs, about 25 rows, 1 program of about 250 lines

## Constitution Check

*GATE: passed before research and again after design.*

- C++ and CMake only, no new Python. Qt-free: links the studio command library, which has no Qt.
- Nothing contacts a provider; no held-out path is read. Historical outputs are untouched.
- No violation to justify.

## Project Structure

```text
tests/cli/studio/lab/contracts/lab-outputs.tsv            the contract rows
tests/cli/studio/lab/check/lab_output_contract_check.cpp  makes the outputs, checks rows, plants renames
tests/cli/CMakeLists.txt                                  program and CTest entry
```

**Structure Decision**: the rows are data, so a reader change edits one line. The check stays beside the other lab checks.

## Complexity Tracking

None.
