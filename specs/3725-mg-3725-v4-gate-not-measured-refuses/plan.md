# Implementation Plan: a v4 gate that cannot measure refuses the edit

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The gate table of the v4 side of `target check` turns every `not_measured` row into a refusal: status `fail`, detail
`<gate>_not_measured`, and the same name in v4's reasons. The hook row without a definition becomes an ordinary
`not_measured` row so it takes the same path (`hook_not_measured`). `target score`, the v1 side and `editGates` keep
building their gate tables as today.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (analysis), no Qt | **Storage**: N/A
**Testing**: CTest `analysis.gate_not_measured_refuses` (mg_core_tests `v4_target_check not_measured`); MG-3718's
`analysis.fault_hook_measured`, `cli.fault_check` and `cli.occurrences_join_position` updated for the new reason
**Target Platform**: Windows x64 of record; Linux, macOS development | **Project Type**: library + CLI
**Constraints**: deterministic; schema ids and codes unchanged | **Scale/Scope**: v4_target.cpp gate table, help text, docs

## Constitution Check

I native toolchain, II deterministic offline core, III confined to mg::analysis::target, IV planted gates per reason,
V targeted tests, VI honest reporting (no silent pass), VII synthetic fixtures. All pass; post-design unchanged.

## Project Structure

```text
src/analysis/v4_target.cpp        # gateJson(refuseUnmeasured), songJson flag, hook row
src/cli/target_cli.cpp            # help line
docs/cli/README.md                # one sentence
tests/analysis/v4_target_check.cpp, tests/analysis/CMakeLists.txt
tests/cli/fault_check.cmake, tests/cli/occurrences_join_position.cmake   # expected reason text
```

## Complexity Tracking

None.
