# Implementation Plan: Package export fidelity report, part 2 of 2 (MG-2614)

**Branch**: `feat/r7-g032-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`exportBundle` keeps the bytes it writes for the full MIDI file and each per-track file, and the score text, and adds a
`fidelity` block to `export_report.json`: each of the three formats read back with the product's readers and counted with
the note matching of MG-2991 (same part and pitch, nearest start within a 1/32 note).

## Technical Context

**Language**: C++20, CMake presets. **Dependencies**: mg_core (exporter, midi). **Testing**: CTest, one Qt-free program.
**Constraints**: mg_core never links Qt; MIDI bytes unchanged; export_report.json gains one block (planted golden
regenerated, old and new hash named); deterministic. **Scale**: one song per export; the read-back costs one parse per file.

## Constitution Check

- Qt-free core and offline: PASS. - Preserve hashes: MIDI bytes unchanged; the export report golden changes as this
feature requires and is named. PASS. - Never silent: every count is written for every format. PASS. - Spec Kit: full. PASS.

## Project Structure

```text
include/midigenesis/export/roundtrip_report.h   + FormatFidelity, exportFidelity()
src/export/roundtrip_report.cpp                 + counts per category, overlaps, matched intervals
src/export/package.cpp                          keep written bytes; rj["fidelity"]
tests/core_standalone/mg2614_fidelity_check.cpp; tests/core/CMakeLists.txt (backlog.r8_341.ac01..ac05)
tests/fixtures/r6_export/planted.export_report.json (regenerated)
```

## Complexity Tracking

None.
