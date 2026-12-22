# Implementation Plan: MusicXML export, part 1 of 2 (MG-2319)

**Branch**: `feat/r7-g032-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2319-mg-2319-extends-mg-102-musicxml-export-part-1-of-2/spec.md`

## Summary

Five additions to the passed MusicXML export (MG-102): an interchange check level in `export_report.json` (AC-1), the
performed onset kept as the note `attack` offset beside the quantized notation and applied by the score reader (AC-2), the
legato marking written as expression text (AC-3), `ws reimport` of an edited score as the next song version (AC-4), and one
proof test of the percussion, later tempo and key, doubled-pitch and per-member-length behaviour that already exists (AC-5).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang development platforms)

**Primary Dependencies**: none new; mg_core only (export, workspace, midi)

**Storage**: song workspace store (existing); export bundle folder (existing)

**Testing**: CTest; one Qt-free check program in mg_core_tests; the existing `export.musicxml_xsd` schema test

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application with a Qt-free core library and CLIs

**Performance Goals**: no measurable change (one extra read-back of the score per export, already done for notation)

**Constraints**: mg_core Qt-free; no network; MIDI export bytes unchanged (MG-1532); scores valid against the vendored
MusicXML 4.0 XSD; on-grid scores without legato keep their bytes

**Scale/Scope**: about 6 source files, 1 test program, 1 golden report regenerated

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++/CMake only, no new tools | pass |
| II Local-first, offline, deterministic | no network; output deterministic (offsets are integers) | pass |
| III Modular engines | export and workspace modules only; Qt-free core kept | pass |
| IV Verified MIDI correctness | MIDI writer untouched; test asserts the bundle MIDI hashes are unchanged | pass |
| V Proportionate verification | 5 named tests, each with a planted fault; schema test covers the new markup | pass |
| VI Honest quality | the report states the schema is not checked by the product; losses still listed | pass |
| VII Provenance | reimport records author `import`, the file name and hash | pass |
| Studio 2.0 | reimport is an atomic validated commit through the workspace service, lock and stale checks kept | pass |

Re-check after Phase 1: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/2319-mg-2319-extends-mg-102-musicxml-export-part-1-of-2/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/interchange-and-reimport.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/package.h        # Interchange struct, makeExportDropReport(song) parameter
src/export/package.cpp                      # attack offsets, legato words, interchange block
src/export/musicxml_import.cpp              # attack applied on read
include/midigenesis/workspace/legacy_import.h, src/workspace/legacy_import.cpp   # LegacyFormat::MusicXml read
include/midigenesis/workspace/midi_reimport.h, src/workspace/midi_reimport.cpp   # score reimport
src/cli_ws/ws_cli.cpp                       # text line names the kind
tests/core_standalone/mg2319_musicxml_part1_check.cpp, tests/core/CMakeLists.txt  # backlog.r8_046.ac01..ac05
tests/fixtures/r6_export/planted.export_report.json   # golden regenerated (interchange block)
tests/cmake/musicxml_xsd_test.cmake         # schema check covers attack and legato words
```

**Structure Decision**: existing modules; no new library or target besides the test program.

## Design

1. **Interchange (AC-1)**: `ExportDropReport::interchange` holds `level`, structure (`run`, `issues`), read-back (`run`,
   `ok`, `notes`, `kept`, `losses`, `error`) and `schema` = "not checked by the product". `makeExportDropReport(score,
   midiFiles, song = nullptr)`: with a score the structure check runs; with a song too, `musicXmlLosses` runs. Level:
   `none` without a score; `structure` when the structure check has no issue; `read_back` when the read-back also succeeds.
   `exportBundle` passes the heard song. The album export caller passes no song (level stops at `structure`, read-back
   `run: false`).
2. **Performed onsets (AC-2)**: in `toMusicXml`, each `Layer` keeps an attack offset per pitch (performed start minus the
   1/32 group onset). The first written piece of a note writes `attack="N"` when N != 0 (tie continuations never do). The
   microtiming item detail ends with "; performed onsets kept as note attack offsets". The reader adds `attack` to the
   start of the note it begins.
3. **Legato words (AC-3)**: per part, a voice-1 onset whose layer articulation is legato and whose previous voice-1 onset
   was not legato gets `<direction placement="above"><direction-type><words>legato</words></direction-type></direction>`
   before its note. The legato drop and unsupported text are removed.
4. **Score reimport (AC-4)**: `LegacyFormat::MusicXml` (name `musicxml`) is read by `readLegacy` with `readMusicXml`; not-read
   findings become dropped items, notation findings warnings. It is not offered by `legacyFormatFromName` or
   `legacyFormatForPath`, so `ws import` is unchanged. `reimportMidi` chooses it when `exporter::isScorePath(path)`, compares
   with the current version's own score read back, uses the reason `import musicxml <file>`, and sets `kind`.
5. **Proof (AC-5)**: one planted song with drums, a tempo change at bar 2, a key change at bar 3, a doubled pitch and a chord
   of two lengths.

## Complexity Tracking

None.
