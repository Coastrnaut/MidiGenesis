# Implementation Plan: MusicXML percussion part for drum tracks

**Branch**: `feat/mg-1266-1269-musicxml` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1269-mg-1269-musicxml-percussion-part-for-drum-tracks/spec.md`

## Summary

`toMusicXml` skips tracks with the drums or percussion role and reports `percussion_track`. After this feature each such
track with notes becomes a part, in track order, written by the same measure writer as pitched parts (voice layers of
MG-1267/MG-1268 included) with these differences: the first measure's attributes carry a percussion clef and no key
(and no later key changes); the part declares one `score-instrument` and one `midi-instrument` (channel, program,
`midi-unpitched` = key + 1) per distinct drum key; each note is `<unpitched>` with the display step and octave of its
key's staff place, an `<instrument id>` link, and an x notehead for cymbals and hi-hats.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: none new; mg_core only (Qt-free)

**Storage**: N/A

**Testing**: CTest; new `core.musicxml_percussion` (`tests/core_standalone/musicxml_percussion_check.cpp`, mg_core);
`export.musicxml_xsd` (`tests/cmake/musicxml_xsd_test.cmake`) additionally requires that at least one validated score
holds an `<unpitched>` note (the generated presets have drums); `core.r6_export_drop_report` drum-only case now expects a
two-part percussion score and no `percussion_track` item; journey golden `tests/journeys/r6/goldens/cli.txt` line
`counts.percussion_track` updated.

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application with CLI and core library

**Performance Goals**: unchanged

**Constraints**: offline, deterministic; songs without drum tracks keep their part list and notes

**Scale/Scope**: `toMusicXml` plus one static drum table (GM keys 35-81)

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: export module only |
| IV Verified MIDI correctness | Pass: MIDI writer untouched; the score is validated against the vendored MusicXML 4.0 XSD |
| V Test-first evidence | Pass: the kick/snare case fails on the current writer (no part, `percussion_track` item) |
| VI Honest quality | Pass |
| VII Provenance/privacy/license | Pass: General MIDI percussion names are a public standard key map, no third-party code |

Post-design re-check: Pass on all.

## Project Structure

### Documentation (this feature)

```text
specs/1269-mg-1269-musicxml-percussion-part-for-drum-tracks/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/percussion-part.md, tasks.md
```

### Source Code (repository root)

```text
src/export/package.cpp                               # percussion parts in toMusicXml, drum table
tests/core_standalone/musicxml_percussion_check.cpp  # new: core.musicxml_percussion
tests/core/CMakeLists.txt                            # registers it
tests/cmake/musicxml_xsd_test.cmake                  # requires one validated <unpitched> note
tests/core_standalone/r6_export_drop_report_check.cpp # drum-only case
tests/journeys/r6/goldens/cli.txt                    # counts.percussion_track line
```

**Structure Decision**: extend the existing writer; the drum table is a file-local constant.

## Complexity Tracking

None.
