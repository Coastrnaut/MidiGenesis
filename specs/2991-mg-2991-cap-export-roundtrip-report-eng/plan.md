# Implementation Plan: Export round-trip report (MG-2991)

**Branch**: `feat/r7-g032-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core function reads the exported score and full MIDI file back with the product's own readers, lists every loss
and judges three intent checks (onsets, loudness order, articulations). The bundle writes it as `roundtrip_report.json` only
with the new option; the CLI sets it with `--roundtrip-report`. The score gains an "ord." text after each legato run, and the
score reader turns "legato" ... "ord." back into the legato articulation.

## Technical Context

**Language**: C++20, CMake presets (MSVC, Ninja). **Dependencies**: mg_core only (exporter, midi). **Storage**: files in the
bundle. **Testing**: CTest, one Qt-free program under tests/core_standalone. **Platform**: Windows x64 primary, Linux/macOS.
**Constraints**: mg_core never links Qt; MIDI bytes never change; MusicXML stays schema-valid (export.musicxml_xsd);
deterministic output. **Scale**: one song per call.

## Constitution Check

- I Platforms: no platform code. PASS. - Qt-free core: new files in src/export (mg_core). PASS.
- Offline: no network, no provider. PASS. - Locks/transactions: read-only on the song. PASS.
- Preserve hashes: MIDI bytes unchanged; MusicXML goldens change only for songs with legato ("ord." added), named in the
  hand-back. PASS. - Spec Kit: full workflow. PASS.

## Project Structure

```text
include/midigenesis/export/roundtrip_report.h   new: RoundTripReport, roundTripReport()
src/export/roundtrip_report.cpp                 new (globbed into mg_core)
include/midigenesis/export/package.h            BundleOptions::roundTripReport
src/export/package.cpp                          "ord." text; bundle writes roundtrip_report.json
src/export/musicxml_import.cpp                  reads "legato"/"ord." words as legato articulation of voice-1 notes
src/cli/main.cpp                                export --roundtrip-report; one summary line
tests/core_standalone/mg2991_roundtrip_report_check.cpp, tests/core/CMakeLists.txt
```

## Complexity Tracking

None.
