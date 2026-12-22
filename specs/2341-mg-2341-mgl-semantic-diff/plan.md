# Implementation Plan: MG-2341 Semantic MGL diff

**Branch**: `feat/r7-g046-mgl` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add `midigenesis mgl diff A B`: both plans go through the existing canonical text formatter (`mgl::formatSource`, text
form); equal canonical texts print `same: A B` (exit 0); otherwise a longest-common-subsequence line diff prints `- `
and `+ ` lines and `differ: N removed, M added` (exit 5). The formatter is not touched.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the MGL library (formatSource, cliExitCode), the CLI helpers in src/cli/mgl_cli.cpp (planSizeOk, readInput, printDiagnostics, parseArgs)

**Storage**: none

**Testing**: CTest `cli.mg2341_mgl_diff` (cmake -P script driving the `midigenesis` binary on planted plans)

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: CLI

**Performance Goals**: O(n*m) line LCS; plans are at most the existing 16 MiB input limit, and typical plans are a few hundred lines

**Constraints**: formatter unchanged and idempotent; no existing MGL file changes; offline

**Scale/Scope**: one CLI function, usage line, docs/mgl/README.md line, one test script, interface index regeneration

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Offline, Qt-free core: the diff lives in the CLI; mg_core unchanged. PASS
- IV MIDI correctness: reads only; writes nothing. PASS
- V Proportionate verification: one CLI test with a planted fault. PASS
- VI Honest quality: "same" means equal canonical form, stated in the Assumptions. PASS

Post-design re-check: PASS.

## Project Structure

```text
src/cli/mgl_cli.cpp                     # cmdDiff, usage line, dispatch
docs/mgl/README.md                      # one command line and sentence
tests/cli/mgl/mg2341_mgl_diff.cmake      # new test script
tests/cli/CMakeLists.txt                 # cli.mg2341_mgl_diff
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for the new test
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated if the subcommand is indexed
```

**Structure Decision**: the LCS lives in the CLI file next to the command; no new library API.

## Complexity Tracking

None. Large inputs: the common prefix and suffix are always trimmed first; when the remaining middle would need more
than 16,000,000 table cells, the middle is printed as all removed then all added (a correct but not minimal diff, with
the counts to match). Typical plan edits never reach this bound.
