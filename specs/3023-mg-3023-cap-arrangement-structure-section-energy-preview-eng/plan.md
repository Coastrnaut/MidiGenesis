# Implementation Plan: MG-3023 Section energy preview

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3023-mg-3023-cap-arrangement-structure-section-energy-preview-eng/spec.md`

## Summary

A read-only preview beside the MG-441 energy curve: per section, the curve's target and measured energy, the parts
entering and leaving (MG-1467 part trajectories) and the controller motions inside the section.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `arrange` (energy_curve), `analysis` (section_texture) | **Storage**: N/A

**Testing**: CTest; check program `energy_preview_check` with modes `layers` and `planted`; existing `core.energy_curve` and section texture tests stay green

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library

**Performance Goals**: 200 bars x 16 tracks under 100 ms (SC-003)

**Constraints**: `buildEnergyCurve`, `EnergyCurve::text`, `sectionTexture`, `partTrajectories` unchanged; Qt-free

**Scale/Scope**: about 1.5 h (GUI panel is a separate split for the studio window slot)

## Constitution Check

II PASS (deterministic); V PASS (planted mode in the same program); VI PASS (descriptive, no quality claim); Qt-free PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/arrange/energy_curve.h` | add `ControllerMotion`, `SectionPreviewRow`, `Result<std::vector<SectionPreviewRow>> sectionEnergyPreview(const Composition&)` and `sectionEnergyPreviewText(rows)`; existing declarations unchanged |
| `src/arrange/energy_curve.cpp` | implement: targets and measured means from `buildEnergyCurve(song).sections`; entering and leaving parts from `analysis::partTrajectories(song)` (`include/midigenesis/analysis/section_texture.h:35`, `sounding` per section); controller motions from `Track::controls` (`ControlEvent{tick,type,a,b}`, `include/midigenesis/core/score.h:35`) with ticks in [section start, next section start) |
| `tests/core_standalone/energy_preview_check.cpp` (new) | modes `layers` (planted four-section song) and `planted` (a preview with motions or exits removed must be rejected by the same comparison) |
| `tests/arrangement.cmake` | after line 51: `mg_test_program(mg_core_tests energy_preview_check ...)`, tests `backlog.mg_3023.ac01_preview_layers_controllers` and `backlog.mg_3023.ac01_planted` |

## Design

- Section span: [startBar, startBar + bars) of each declared section in start order, converted with the song's time map (as the energy curve does).
- Motion: per (track, type, controller number) with >= 2 distinct values in the span; direction up when last > first and values never fall, down when the reverse, else both; pitch bend uses signed values.
- Program changes: "program N -> M" list, separate from motions.
- Controller names: "volume" (7), "pan" (10), "expression" (11), "sustain" (64), "modulation" (1), "brightness" (74), else "cc N".

## Planted faults

- `planted` mode builds the expected rows, removes the chorus motion (and, second sub-case, the outro exits) and asserts the comparison reports a mismatch; prints "energy_preview_check: OK planted (2 faults rejected)".

## Complexity Tracking

None.
