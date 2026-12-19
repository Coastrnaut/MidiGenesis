# Implementation Plan: MG-1472 harmony overlay

**Branch**: `feat/w1-g014-evaluation` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free view model in mg_core (`mg::analysis`): `harmonyOverlay(song, firstBar, bars)` builds one row per bar with the
authored chords (chord track) and, apart, the analysed chord read by `gen::estimateBarChords` for that bar in the key in
force there, plus the bar's state (analysed, no chord data, unanalysed). `chooseAnalysedChord(song, overlay, bar)` is the
only writer. `labelMark` gives authored/inferred, `explainSpelling` the two spelling rules and the choice,
`harmonyTooltip()` the registry card text of harmony.chord_tone_ratio, `harmonyPassages` the state runs.

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: `gen::estimateBarChords` (chord_fit.h), `theory::spellPitchClass`,
`theory::keyPrefersFlats`, `metricCardText` / `findMetricSpec` (metric_registry.h). **Storage**: none.
**Testing**: tests/analysis/harmony_overlay_check.cpp (parts overlay, provenance, spelling, tooltip, passages) registered
under the four backlog names. **Constraints**: Qt-free; read-only except the explicit choice; deterministic.
**Scale/Scope**: ~220 lines, one header.

## Constitution Check

- Principle II (Qt-free core): pass. Principle V (tests): planted song per story. Principle VI (no validity claims): the
  tooltip is the registry card verbatim; no new counts.

## Project Structure

```text
include/midigenesis/analysis/harmony_overlay.h   new
src/analysis/harmony_overlay.cpp                 new (globbed into mg_core)
tests/analysis/harmony_overlay_check.cpp         new
tests/analysis/CMakeLists.txt                    registration
```

Phase 0/1: [research.md](research.md), [data-model.md](data-model.md), [contracts/harmony-overlay.md](contracts/harmony-overlay.md),
[quickstart.md](quickstart.md). Constitution re-check after design: pass.
