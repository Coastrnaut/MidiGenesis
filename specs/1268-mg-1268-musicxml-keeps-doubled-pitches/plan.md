# Implementation Plan: MusicXML keeps doubled pitches

**Branch**: `feat/mg-1266-1269-musicxml` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1268-mg-1268-musicxml-keeps-doubled-pitches/spec.md`

## Summary

`toMusicXml` (`src/export/package.cpp`) merges a second note of the same pitch at one quantized onset and reports
`duplicate_pitch`. With MG-1267's voice layers in place, a doubling becomes one more layer: within one length class the
first note of each pitch stays in that class's first layer, the second note of a pitch goes to the class's second
layer, and so on. Layers keep MG-1267's order (longer lengths first, then repeat layers within a length), so voice
numbers stay dense. Two tracks that double a pitch are already two parts; the test checks that too.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: none new; mg_core only (Qt-free)

**Storage**: N/A

**Testing**: CTest; `core.musicxml_voices` (shared with MG-1267) gains the doubling cases; `core.r6_export_drop_report`
and `cli.r6_export_report` drop the planted `duplicate_pitch` expectation (the MG-648 planted fixture still holds the
doubling and now must show both notes).

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application with CLI and core library

**Performance Goals**: unchanged

**Constraints**: offline, deterministic; songs without doublings keep voice 1 only

**Scale/Scope**: the layer builder of MG-1267 plus tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass |
| II Offline deterministic core | Pass: no network, fixed layer order |
| III Modular engines | Pass: export module only |
| IV Verified MIDI correctness | Pass: MIDI writer (and its MG-648 overlap fix) untouched |
| V Test-first evidence | Pass: the doubling case fails on the current writer (one C4 read back) |
| VI Honest quality | Pass |
| VII Provenance/privacy/license | Pass |

Post-design re-check: Pass on all.

## Project Structure

### Documentation (this feature)

```text
specs/1268-mg-1268-musicxml-keeps-doubled-pitches/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/doubled-pitches.md, tasks.md
```

### Source Code (repository root)

```text
src/export/package.cpp                                # layer builder: repeat pitches open further layers
tests/core_standalone/musicxml_voices_check.cpp       # doubling cases (one track, two tracks, three-fold)
tests/core_standalone/r6_export_drop_report_check.cpp # planted list without duplicate_pitch
tests/scripts/r6_export_report_check.cpp              # planted kinds without duplicate_pitch
tests/fixtures/r6_export/planted.export_report.json   # golden regenerated once for the group
```

**Structure Decision**: extend MG-1267's layer builder; no new files beyond the shared check.

## Complexity Tracking

None.
