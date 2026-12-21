# Implementation Plan: Realised register collisions per section and lint purity (MG-2591)

**Branch**: `feat/g-mgl-lint` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2591-mg-2591-extends-mg-619-mgl-plan-lint/spec.md`

## Summary

Add a per-section breakdown of realised register collisions to the MG-638 register planner. A new Qt-free function in the
`arrange` module partitions the colliding notes of a composition (same definition as `registerCollisions`, same
collision masks) by the section each note starts in. `mgl::planRegisters` fills `sectionsBefore`/`sectionsAfter` from the
first seed's compiled song of the current plan and the chosen layout; the JSON report and the text report gain the
breakdown, and the strict MCP output schema of `mgl.registers` gains the optional fields. A new Qt-free check
`core.mgl_lint_purity` demonstrates that `mgl::lintPlan` is a pure function (AC-4). AC-2 cites MG-625's
`core.prompt_kit_plan`.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), CMake presets

**Primary Dependencies**: mg_core modules arrange (register planner masks), mgl (register plan, lint, format, parser);
mg_mcp (tool output schema); CLI `midigenesis mgl registers`

**Storage**: none

**Testing**: `core.register_planner` (extended: per-section sums equal song totals, planted two-section plan, unchanged
existing outputs), new `cli.mgl_registers_sections` (text output lists section lines), new `core.mgl_lint_purity`,
`unit.mcp_mgl_registers_bounds` (MCP output still validates against the strict schema), cited `core.prompt_kit_plan`

**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same sources)

**Project Type**: library + CLI + MCP tool

**Performance Goals**: the breakdown reuses the collision masks already built (one extra pass over notes); no extra
compile

**Constraints**: mg_core stays Qt/network free; arrangement.register_collisions and every metric unchanged (decision
325); every pre-existing output field unchanged

**Scale/Scope**: one function, two report fields, one text block, one schema extension, two new tests

## Constitution Check

- I Native toolchain: MSVC/CMake only. PASS.
- II Local-first deterministic core: computation in mg_core, offline, deterministic. PASS.
- III Modular engines: no engine change. PASS.
- IV MIDI correctness: no MIDI output changed. PASS.
- V Proportionate verification: feature tests plus the touched CLI/MCP suites. PASS.
- VI Honest quality: counts are guards (where collisions happen), no quality claim; no metric changed. PASS.
- VII Provenance: test plans are project-written MGL. PASS.
- Studio 2.0: nothing applied or stored; read-only reports. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/arrange/register_planner.h   # SectionCollisions, registerCollisionsBySection()
src/arrange/register_planner.cpp                 # partition of the colliding notes by section
include/midigenesis/mgl/register_plan.h          # RegisterPlan::sectionsBefore/After, outsideSectionsBefore/After
src/mgl/register_plan.cpp                        # fill, JSON, text lines
src/mcp/tools/mgl_tools.cpp                      # mgl.registers output schema: optional properties
tests/core_standalone/register_planner_check.cpp # extended
tests/register_planner.cmake                     # cli.mgl_registers_sections
tests/mgl/lint_purity_check.cpp + tests/mgl/CMakeLists.txt   # core.mgl_lint_purity
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for the new cli test if the core filter drops it
```

## Divergence notes

- Stacked on feat/g-mgl-extends (MG-2589, 2394, 2639, 2635, unmerged); no file overlap with those features.
- MG-3792 and MG-3793 (split from this id) are specified separately.
