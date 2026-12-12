# Implementation Plan: MusicXML dynamics from note velocities

**Branch**: `feat/mg-1266-1269-musicxml` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1266-mg-1266-musicxml-dynamics-from-note-velocities/spec.md`

## Summary

`toMusicXml` writes no dynamics and reports `velocities` dropped per part. This feature gives every voice-1 onset a
level (the band of its loudest note, all layers included) and writes a
`<direction placement="below"><direction-type><dynamics><LEVEL/></dynamics></direction-type><sound dynamics="D"/></direction>`
right before the onset's first note whenever the level differs from the last one written in the part (always at the
first onset). D = round(100 * loudest velocity / 90). Ties carried into a measure get no mark. The `velocities` item
becomes `changed` with the note and mark counts.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: none new; mg_core only (Qt-free)

**Storage**: N/A

**Testing**: CTest; new `core.musicxml_dynamics` (`tests/core_standalone/musicxml_dynamics_check.cpp`, mg_core);
`export.musicxml_xsd` validates the marks; MG-648 checks (`core.r6_export_drop_report`, `cli.r6_export_report`) accept
`velocities` as `changed`; golden `tests/fixtures/r6_export/planted.export_report.json` and journey golden
`tests/journeys/r6/goldens/cli.txt` (`counts.velocities`) regenerated as an explicit score-output version change.

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application with CLI and core library

**Performance Goals**: unchanged

**Constraints**: offline, deterministic; every score changes (explicit version change, recorded in the commit and in
the goldens' update)

**Scale/Scope**: `toMusicXml` and tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass |
| II Offline deterministic core | Pass: fixed band table, no randomness |
| III Modular engines | Pass |
| IV Verified MIDI correctness | Pass: MIDI untouched; score validated by the XSD test |
| V Test-first evidence | Pass: ramp test fails on the current writer (0 marks) |
| VI Honest quality | Pass: marks are a fixed mapping, not a judgement; documented as quantization (report `changed`) |
| VII Provenance/privacy/license | Pass |

Post-design re-check: Pass on all. Historical fixture hashes: score bytes change for every song; goldens that record
score bytes or report counts are updated in the same change (explicit version change, constitution "preserve fixture
hashes or version changes explicitly").

## Project Structure

### Documentation (this feature)

```text
specs/1266-mg-1266-musicxml-dynamics-from-note-velocities/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/dynamics.md, tasks.md
```

### Source Code (repository root)

```text
src/export/package.cpp                              # level per onset, direction before the onset's first note
tests/core_standalone/musicxml_dynamics_check.cpp   # new: core.musicxml_dynamics
tests/core/CMakeLists.txt                           # registers it
tests/core_standalone/r6_export_drop_report_check.cpp, tests/scripts/r6_export_report_check.cpp
tests/fixtures/r6_export/planted.export_report.json, tests/journeys/r6/goldens/cli.txt
```

**Structure Decision**: one writer change; band table file-local.

## Complexity Tracking

None.
