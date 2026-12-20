# Implementation Plan: Section overrides produce the planned track activity (MG-1967)

**Branch**: `feat/g012-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free report `mgl::sectionActivity(doc, seed)` (src/mgl/section_activity.cpp, header
include/midigenesis/mgl/section_activity.h) builds the arrangement (`compileArrangement`) for the planned state of each
(track, section position) pair: silent `muted` (override MUTE), `not_in_sections` (no arrangement cell because SECTIONS
leaves it out), `below_energy_entry` (ARRANGE ENERGY with the section's start energy below the cell's entry: the
`energy_entry` parameter, else 0.4 for pad, strings, arpeggio, winds, brass and percussion, the MG-3756 rule) or
`playing` with the cell density. It compiles the plan once with the seed and, when any ENGINE cell has density below 1,
once more from a copy with every track and override DENSITY removed. Notes are counted per track name and section tick
range. `checkSectionActivity` adds the violations (FR-004); `sectionActivityText` and `sectionActivityJson` give the two
forms. Nothing else changes.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core mgl (parser, arrangement, compiler, timeline) |
**Testing**: `mgl.section_overrides` (mg_core_tests `section_overrides_check`, planted plans) | **Constraints**: Qt-free,
deterministic, no compile or CLI output change | **Scale**: tracks x sections cells, two compiles at most.

## Constitution Check

- II Qt-free deterministic core: plain C++ in src/mgl. PASS.
- IV Verified MIDI correctness: the guard reads the compiled notes, not the plan alone. PASS.
- V Proportionate verification: one targeted test with planted plans. PASS.
- No MGL grammar, diagnostic or output change, so no versioning entry is needed. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/mgl/section_activity.h   # ActivityCell, ActivityReport, sectionActivity, text, json
src/mgl/section_activity.cpp
tests/mgl/section_overrides_check.cpp, tests/mgl/CMakeLists.txt   # mgl.section_overrides
```

Generated indexes that list public headers are regenerated with their writers when a header is added.

## Complexity Tracking

None.
