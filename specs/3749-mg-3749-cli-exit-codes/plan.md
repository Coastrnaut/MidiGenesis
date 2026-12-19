# Implementation Plan: Exit codes (MG-3749)

**Branch**: `feat/mg-3748-3752-cli-chart-ux` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3749-mg-3749-cli-exit-codes/spec.md`

## Summary

Keep the codes the command line already documents (0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 write) and make the listed commands follow them: a core refusal whose code means "this name or value does not exist" is mapped to 2 in the CLI, `analyze --weights` with an unknown profile fails with 2, and the usage text gains one line naming the codes. Core libraries and the MCP tools are not changed.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (chart writer, analysis profiles); the CLI option tables (unknown options already exit 2)

**Storage**: N/A

**Testing**: CTest CMake script `cli.exit_codes` on the committed fixture; existing chart tests

**Target Platform**: Windows x64 (record), Linux and macOS dev

**Project Type**: CLI

**Performance Goals**: N/A (exit-path change only)

**Constraints**: No change to stdout of successful runs; MCP parity of refusal codes kept (same bracketed code)

**Scale/Scope**: 7 listed commands

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Deterministic core: no core change. PASS
- III Modular engines: CLI mapping only. PASS
- IV MIDI correctness: unaffected. PASS
- V Proportionate verification: one targeted test plus the existing chart tests. PASS
- VI Honest claims: N/A. PASS
- VII Provenance: planted fixtures only. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/3749-mg-3749-cli-exit-codes/ (plan, research, data-model, quickstart, contracts/exit-codes.md, tasks)
src/cli/main.cpp                 # chartRefusalCode(): bad-argument codes -> 2; analyze --weights; usage line
tests/cli/exit_codes.cmake       # AC-1..AC-3
tests/cli/CMakeLists.txt         # registers cli.exit_codes
```

**Structure Decision**: one CLI helper maps refusal codes; every chart command uses it.

## Complexity Tracking

None.
