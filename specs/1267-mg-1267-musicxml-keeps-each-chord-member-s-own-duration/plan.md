# Implementation Plan: MusicXML keeps each chord member's own duration

**Branch**: `feat/mg-1266-1269-musicxml` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1267-mg-1267-musicxml-keeps-each-chord-member-s-own-duration/spec.md`

## Summary

The MusicXML writer (MG-102, `toMusicXml` in `src/export/package.cpp`) groups a track's notes by quantized onset and
writes each group as one chord at its longest length (MG-648 reports `chord_duration`). This feature splits each onset
group into voice layers: the longest quantized length keeps voice 1 (the current notation, byte for byte), and every
shorter length becomes one more layer, written as voice 2, 3, ... after voice 1 in each measure, preceded by a
`<backup>` to the measure start and with `<forward>` over its silent spans. MG-1268 reuses the same layers for doubled
pitches. The `chord_duration` report item disappears.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: none new; mg_core only (Qt-free)

**Storage**: N/A (writes `score.musicxml` text as before)

**Testing**: CTest; new Qt-free check `core.musicxml_voices` (`tests/core_standalone/musicxml_voices_check.cpp`, links
mg_core, registered in `tests/core/CMakeLists.txt` through `mg_test_program(mg_core_tests ...)`); updated
`core.r6_export_drop_report`, `cli.r6_export_report` (golden fixture `tests/fixtures/r6_export/planted.export_report.json`);
schema check `export.musicxml_xsd` unchanged and expected to pass.

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application with CLI and core library

**Performance Goals**: export time unchanged in order (one extra pass over each onset group)

**Constraints**: offline, deterministic; voice 1 bytes unchanged for onsets with one length; Qt-free core

**Scale/Scope**: one function (`toMusicXml`) and its tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: plain C++20 in mg_core, no platform code |
| II Offline deterministic core | Pass: no network, no randomness; same song gives same bytes |
| III Modular engines | Pass: change stays inside the export module |
| IV Verified MIDI correctness | Pass: MIDI writer untouched; score read back by the test |
| V Test-first evidence | Pass: `core.musicxml_voices` fails on the current writer (longest-length notation) |
| VI Honest quality | Pass: no quality claim; notation fidelity only |
| VII Provenance/privacy/license | Pass: no new dependency |

Post-design re-check: unchanged (Pass on all).

## Project Structure

### Documentation (this feature)

```text
specs/1267-mg-1267-musicxml-keeps-each-chord-member-s-own-duration/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/musicxml-voices.md
└── tasks.md
```

### Source Code (repository root)

```text
src/export/package.cpp                         # toMusicXml: voice layers, per-voice measure writer
tests/core_standalone/musicxml_voices_check.cpp  # new: core.musicxml_voices
tests/core/CMakeLists.txt                       # registers core.musicxml_voices
tests/core_standalone/r6_export_drop_report_check.cpp  # MG-648 planted list without chord_duration
tests/scripts/r6_export_report_check.cpp        # planted kinds without chord_duration
tests/fixtures/r6_export/planted.export_report.json   # golden report regenerated (explicit version change)
```

**Structure Decision**: single function change in the existing export module plus one new core check; no new public
header symbols.

## Complexity Tracking

None.
