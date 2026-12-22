# Implementation Plan: Cadence on the ensemble and previewed against the section harmony (MG-2362)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Extend `harmony.apply` (src/mcp/tools/harmony_tools.cpp, `apply` at ~303, schema at ~448) with an additive `cadence`
list and a `preview` flag. A Qt-free helper `harmonyCadenceRows(const mgl::Project& before, const mgl::Project& after,
const std::string& harmony)` in src/analysis/harmony_cadence_rows.cpp (new; header
include/midigenesis/analysis/harmony_cadence_rows.h) walks the plan sections (`Document::sections`,
include/midigenesis/mgl/ast.h `SectionStmt::harmony`), reads the planned cadence from the roman numerals of the last two
`ChordEvent`s in each section (`theory::classifyCadence` + `cadenceName`, include/midigenesis/theory/theory.h:75), the
ensemble cadence from `sectionCadences` (include/midigenesis/analysis/section_cadence.h, MG-1985), and the goal from the
harmony's `HarmonyStmt::cadences` (`CadenceGoal`). Preview copies the target project (`resolveTarget`,
src/mcp/tools/tool_support.h:222) and runs `mgl::applyTransaction` (include/midigenesis/mgl/transaction.h:102) on the copy
without `createCandidate` (src/mcp/workspace.cpp:250).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (analysis, theory, mgl), mg_mcp | **Storage**: none new;
preview stores nothing | **Testing**: Qt unit test tests/unit/test_mcp_harmony.cpp (new functions) and
`backlog.r8_089.ac01/ac02` through `mg_add_backlog_qtest` in tests/qt/CMakeLists.txt with a new program
tests/qt/mg2362_harmony_cadence_check.cpp (uses tests/support/mcp_workspace_fixture.h) | **Target Platform**: Windows of
record, Linux, macOS | **Project Type**: desktop + MCP server | **Performance Goals**: one extra section-cadence pass per
side; under 100 ms on a 200-bar song | **Constraints**: additive output, MG-753 checkers untouched, offline |
**Scale/Scope**: about 2.5 h

## Constitution Check

Qt-free core (helper in src/analysis) PASS; offline, deterministic PASS; MCP tools stay propose-only (preview writes
nothing; apply still makes a temporary candidate only) PASS; no metric value, registry row or CHART input change PASS;
descriptive wording PASS.

## Design notes

- Section bar spans come from the plan's section order and `bars` (as the compiler lays them out); the section's
  chord events are those with start inside the span on the score's chord track.
- Subtype mapping for `agrees`: PAC/IAC -> authentic, HC -> half, PC -> plagal, DC -> deceptive, none -> none, unknown
  never agrees.
- `notes_changed`: any note of any track differs between before and after scores (compare `Track::notes`).
- `goal_met`: planned cadence name equals goal type; null without a goal.
- Result note: "cadence readings are descriptive (planned: chord numerals; ensemble: all pitched parts together), not
  a quality judgement".

## Project Structure

```text
include/midigenesis/analysis/harmony_cadence_rows.h (new), src/analysis/harmony_cadence_rows.cpp (new)
src/mcp/tools/harmony_tools.cpp            # apply: cadence rows, preview; schema update
tests/unit/test_mcp_harmony.cpp            # existing suite stays green
tests/qt/mg2362_harmony_cadence_check.cpp (new), tests/qt/CMakeLists.txt
tests/resources/generated/reference/interfaces/interface-index.json (regenerated MCP schema)
```

## Splits

None (about 2.5 h; both ACs share the row walk).

## Complexity Tracking

None.
