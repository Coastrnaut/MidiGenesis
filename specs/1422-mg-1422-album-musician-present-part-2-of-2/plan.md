# Implementation Plan: Boundary report with novelty proposals and the play range (MG-1422 part 2)

**Branch**: `feat/r7-g147-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free): `analysis::boundaryReport(song, options)` in a new `include/midigenesis/analysis/boundary_report.h` /
`src/analysis/boundary_report.cpp` (schema `mg.boundary_report/1`). It lists the declared boundaries with the frozen
MG-756 seam values at each bar (read from the existing seam report, unchanged) and the checkerboard novelty of the
existing novelty curve (unchanged), and proposes boundaries at local novelty peaks >= 0.25 (a plateau of equal values counts once, at its first bar) that lie at least 2
bars from every declared boundary. `boundaryPlayRange(song, bar, around)` reuses the MG-501 loop region
(`transport::planLoopRegion(song, b, b, around, around - 1)`) and `boundaryExcerpt` reuses `analysis::cutBars`.
CLI: read-only `studio album boundaries --track ID [--select N] [--around BARS] [--out DIR] [--overwrite]` in a new
`src/cli/studio/studio_album_boundaries.cpp`. Tests: `core.analysis.boundary_novelty_proposals` (new driver
`tests/analysis/boundary_report_check.cpp`) and `cli.studio.album_boundaries` (new G147 driver).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (seam report, form novelty, loop region, cutBars,
album store), mg_studio_cli | **Storage**: none (read-only; the excerpt file only with --out) | **Testing**: CTest
in-process drivers | **Target Platform**: Windows x64 (+ Linux, macOS dev) | **Project Type**: library + CLI
**Performance Goals**: one seam report and one novelty curve per call | **Constraints**: Qt-free core, deterministic,
offline; frozen seam files untouched; CLI text names no seam pattern (governance.r6_seam_contract_frozen)
**Scale/Scope**: songs up to the novelty curve's 256 analysed bars; later bars get no novelty

## Constitution Check

- Qt-free core: the report lives in mg_core and uses no Qt. Pass.
- Offline and deterministic: no provider, no network, no clock. Pass.
- Advisory, user approval: nothing is changed; proposals are suggestions only. Pass.
- Frozen measures: the seam report and novelty curve are called, not changed; the seam guard's CLI allow-list is not
  touched because the CLI calls only the new boundary report. Pass.
- Interfaces: the new command is regenerated in the catalogues and the interface index. Pass.
- No metric registry row (decision 325). Pass.

## Project Structure

```text
include/midigenesis/analysis/boundary_report.h     # BoundaryEntry, BoundaryReport, boundaryReport, play range, excerpt, JSON
src/analysis/boundary_report.cpp
src/cli/studio/studio_album_boundaries.cpp         # studio album boundaries
src/cli/studio/studio_core.h, studio_commands.cpp  # registration (one line each)
tests/analysis/boundary_report_check.cpp, tests/analysis/CMakeLists.txt
tests/cli/studio/album_g147/album_g147_check.cpp, tests/core/CMakeLists.txt, core-step-dropped-tests.tsv
generated: command-catalog.md, cli-reference.md, studio.py api block, interface-index.json
```

## Split

The studio window part (the album panel lists the boundaries and plays the selected range) belongs to the studio
window slot; the play range JSON is the input it needs.

## Complexity Tracking

None.
