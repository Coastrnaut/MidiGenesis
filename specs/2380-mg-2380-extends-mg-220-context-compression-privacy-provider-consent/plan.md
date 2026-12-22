# Implementation Plan: Output headroom before a long request (MG-2380)

**Branch**: `feat/r7-g003-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A pure core function `outputHeadroom(window, estimatedInput, requestedOutput)` next to MG-220's context compression
returns the output tokens left, the fit, the shortfall and the preview line of the Clarifications. `compressContext`
is unchanged (nothing is dropped to make room). AC-2 asserts the summary's `schema`/`version` fields.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_core (`orchestration/context_compression`)
**Storage**: none
**Testing**: CTest; `backlog.r8_107.ac01` (headroom) and `backlog.r8_107.ac02` (schema), one program
`mg2380_output_headroom_check` with an argument
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same sources)
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: n/a
**Constraints**: mg_core Qt-free and network-free; no GUI change (preview wiring is a split part)
**Scale/Scope**: one struct, one function, one check program

## Constitution Check

- II Qt-free core, no network. PASS
- Minimised payloads, nothing locked dropped silently: the function never touches the context. PASS
- V Honest verification: planted MG-220 statement (input only) is refused by the same assertions. PASS
- Goldens: none change. PASS

## Project Structure

```text
include/midigenesis/orchestration/context_compression.h   # OutputHeadroom, outputHeadroom
src/orchestration/context_compression.cpp                   # implementation
tests/core_standalone/mg2380_output_headroom_check.cpp      # ac01 headroom / ac02 schema
tests/privacy_provider.cmake                                # registration
```

## Complexity Tracking

None.

## Results

- Built mg_core_tests. Targeted run after `git merge main` (19/19 passed): backlog.r8_107.ac01, backlog.r8_107.ac02,
  test_orch_context, governance checks.
- Planted fault caught: the MG-220 preview (input estimate only) fails the headroom assertions.
- Goldens: none changed; the summary text is byte-identical with and without a headroom statement.
- Split proposed: showing the line in the studio request preview window (GUI, ia-catalogue entries).
