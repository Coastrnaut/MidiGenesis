# Implementation Plan: a v4 gate that cannot measure refuses the edit

**Branch**: `feat/mg-3724-3725-relock` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The gate table of the v4 side of `target check` turns every `not_measured` row into a refusal: status `fail`, detail
`<gate>_not_measured`, and the same name in v4's reasons. The hook row without a definition becomes an ordinary
`not_measured` row so it takes the same path (`hook_not_measured`). `target score`, the v1 side and `editGates` keep
building their gate tables as today, except that case b fails in both check and editGates (ruling of 2026-12-20, below).

Research §25 update (FR-007, FR-008): the parent-relative gate_term row in `parentRows` sorts each gate term by what the
parent and the edit can measure: unknown in both → not applied and named; known in the parent, unknown in the edit →
row not_measured (so the v4 switch refuses it as `gate_term_not_measured`), named; unknown in the parent, known in the
edit → applied to the edit's own band (outside → moved list, kind "outside the band (not measured in the parent)").
A gate row carries an optional named list that the gate table writes as the row's `not_measured` key only when set.
`checkTarget` asks `songJson` to name the v1 side's unknown gate terms; `target score` does not, so its bytes stay.
Research ruling 2026-12-20: case b fails the row in parentRows itself (reason `gate_term_not_measured`), so the check
and editGates behave alike; the row carries `gate_terms_all_unmeasured` when no gate term is measured in the parent;
`printText` in src/cli/target_cli.cpp names the listed terms per side.
`creditFamilies` (MG-3724) returns the parent's own GRADED when every credited family value equals the parent's.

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
src/analysis/v4_target.cpp        # gateJson(refuseUnmeasured), songJson flags, hook row, gate_term by parent (§25), credit guard
src/cli/target_cli.cpp            # help line
docs/cli/README.md                # one sentence
tests/analysis/v4_target_check.cpp, tests/analysis/CMakeLists.txt
tests/cli/fault_check.cmake, tests/cli/occurrences_join_position.cmake   # expected reason text
```

## Complexity Tracking

None.
