# Implementation Plan: MG-2502 Theme check in the diagnose output (extends MG-440)

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2502-mg-2502-extends-mg-440-motif-lane/spec.md`

## Summary

Add a Qt-free `buildThemeCheck(song)` next to the MG-440 motif lane: one entry per stored motif and per referenced but
unstored id, with checked/skipped status, counts, skip reason and a derived flag computed by applying the MG-440
relation rule between stored definitions. `evaluate.diagnose` gets an optional `motif_check` input that adds the
block to its result; the default result is unchanged.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (`arrange` module), the MCP tool layer | **Storage**: N/A

**Testing**: CTest standalone core check (case ac01) plus the existing MCP evaluation and stdio catalogue tests

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core + MCP tools

**Performance Goals**: theme check under 50 ms on a 200-bar song with 20 motifs (pairwise definition comparison)

**Constraints**: read-only; Qt-free core; default diagnose result byte-identical; no registry rows; CHART not read

**Scale/Scope**: about 1.5 h

## Constitution Check

II offline/deterministic PASS; III modular (new function in `arrange`, tool option additive) PASS; V proportionate
(one planted case plus the catalogue check) PASS; VI no quality claim PASS. Post-design: PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/arrange/motif_lane.h` | add `ThemeCheckEntry`, `ThemeCheck`, `buildThemeCheck(const Composition&)`; `buildMotifLane`, `relateToMotif` unchanged |
| `src/arrange/motif_lane.cpp` | implement `buildThemeCheck` from `buildMotifLane(song)` (occurrences, unknown reasons) and `relateToMotif` between stored definitions (scale size of the start key) |
| `src/mcp/tools/evaluation_tools.cpp` | `diagnose` (line 475): read optional `motif_check`; when true add `result.motif_check`; schema (line ~815): add the optional boolean input and the optional output object |
| `tests/fixtures/mcp/interop/tools.catalog.txt` | the `evaluate.diagnose` schema hash line is regenerated (WRITE_TOOLS route of `tests/cmake/mcp_stdio_test.cmake`) |
| `tests/resources/generated/reference/interfaces/interface-index.json` | regenerate and check (0 defects) if the index lists tool inputs |
| `tests/core_standalone/mg2502_theme_check_check.cpp` | new: case ac01 (four-theme song built in code; also the MCP route with and without `motif_check`) |
| `tests/core/CMakeLists.txt` | register `backlog.r8_229.ac01` on `mg_core_tests` |

## Design

- Entries: stored motifs in `Composition::motifs` order, then unknown ids from note tags sorted; status from the lane:
  occurrences > 0 -> checked (count, known count, unknown counts by `unknownReasonText`), stored with none ->
  skipped "no tagged notes", not stored -> skipped "motif not stored", a later definition with an id that an earlier one has -> skipped
  "an earlier theme has this id".
- Derived: for motif j, the first i < j with `relateToMotif(motifs[i], steps(j), durations(j), scaleSize).known`;
  label from `MotifRelation::label()`; further matches under `alsoMatches`. A theme shorter than its source needs three notes, one as long as
  its source two (changed 2026-12-31).
- Diagnose: the motif block is computed on the same shown revision as the metric localization; lines clipped with
  the tool's `clip`.

## Planted fault

Changed 2026-12-31: patches of the product outside the repository (P1 to P3 in tasks.md, T010), no switch in the test. P1 leaves skipped
themes out, as MG-440 does -> ac01 fails.

## Splits

- Motif lane panel display (src/gui/motif_lane_panel.*): studio window slot.

## Complexity Tracking

None.
