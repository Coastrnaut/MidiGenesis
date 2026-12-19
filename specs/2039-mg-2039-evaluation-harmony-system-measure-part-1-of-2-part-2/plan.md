# Implementation Plan: Duration-aware chord fit against the heard harmony (MG-2039)

**Branch**: `feat/g018-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free analysis function measures, per pitched track, the chord-tone share of the time its notes sound under a
chord, following each note through every chord change (span reading). The adherence instrument's `chord_fit` block
shows it beside the unchanged onset reading, with no pass line. The onset reading, its 0.5 line and every metric stay
as they are.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core analysis (`HarmonicSettings`, `harmonicSettingsFrom`, `detail::isPitched`)

**Storage**: N/A

**Testing**: Qt-free check in `mg_core_tests` (CTest `evaluation.chord_fit_span`)

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library (mg_core) plus report fields

**Performance Goals**: O(notes x chords) per track, linear scans like the onset reading; songs of a few thousand notes in
milliseconds

**Constraints**: Qt-free; deterministic; metric_song.cpp, metric registry and seam-frozen files untouched

**Scale/Scope**: one header, one source file, a dozen lines in the instrument, one check

## Constitution Check

- II Deterministic core: pure integer tick arithmetic plus one division per track. Pass.
- V Proportionate verification: planted cases for the held note, the gap and onset equality. Pass.
- VI Honest quality: descriptive share, no pass line, the onset rule's limits stay stated. Pass.
- Frozen records: E29 reads `kChordFitThreshold` and `chordToneTime` through the autonomy loop; neither changes. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/2039-mg-2039-evaluation-harmony-system-measure-part-1-of-2-part-2/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/span-chord-fit.md, tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/chord_fit_span.h     # new: SpanChordFit, spanChordFitByTrack
src/analysis/chord_fit_span.cpp                   # new
src/analysis/adherence/adherence_instrument.cpp   # chord_fit: span fields, span_pass_line, span_note
tests/core_standalone/chord_fit_span_check.cpp    # new: evaluation.chord_fit_span
tests/adherence.cmake                             # registration
```

**Structure Decision**: a separate module, so metric_song.cpp (which the CHART and the song metrics read) is not edited.
The chord-at and chord-tone rules are restated there and a test pins span = onset when no note crosses a change.

## Complexity Tracking

None.
