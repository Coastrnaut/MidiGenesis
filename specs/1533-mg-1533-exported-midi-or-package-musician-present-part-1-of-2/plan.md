# Implementation Plan: MG-1533 controller ramps, export marks round trip, honest export report

**Branch**: `feat/w1-export-owner` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

AC-1: `roll::rampLine` (include/midigenesis/pianoroll/expression.h, src/pianoroll/expression.cpp) keeps every grid point of
a straight line (unlike `drawLine`, which drops repeated values); `ExpressionLaneWidget` (src/gui/expression_lane.cpp)
uses it on Shift-drag. AC-2: `readMusicXml` (src/export/musicxml_import.cpp) reads `<rights>` into metadata `licence`.
AC-3: `exporter::dropAudibility(kind)` and `exportDropClassLines` (package.h/.cpp), printed by `exportOne`. AC-4: test-only
independent reader (tests/export/independent_reader.cpp). AC-5: `exporter::exportReportRows(report)` used by
`MainWindow::exportBundleTo` (status tool tip and accessible description, `exportReportView()` accessor). AC-6:
`exporter::registerCheck(song)` (package.h/.cpp, instrument ranges via `theory::instrumentInSong`) printed by `exportOne`
and shown by the studio bundle export and the guided export. AC-7: `toMusicXml` adds top_voice_accent drops.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake
**Primary Dependencies**: mg_core (pianoroll, export, theory); Qt Widgets only for the lane and window text
**Testing**: CTest; modes of tests/export/export_owner_check.cpp (shared with MG-1530) plus independent_reader.cpp; the
CLI lines are checked from cmake scripts in tests/export/
**Target Platform**: Windows x64 (Linux, macOS dev)
**Constraints**: mg_core Qt-free; export_report.json schema unchanged; bytes change only for songs with accented chord tops
**Scale/Scope**: 7 ACs, about 400 lines of product code

## Constitution Check

- II deterministic/offline: all pure functions, no network. PASS
- IV verified MIDI correctness: AC-4 independent reader. PASS
- VI honest quality: drops are listed, never hidden; audible class on the safe side. PASS
- VII provenance and licence preservation: marks read back from both formats. PASS
- Qt-free core: new logic in mg_core; GUI only displays. PASS
- Fixture hashes: version note below. PASS (documented)

**Version note**: export_report.json keeps schema `midigenesis.export_report` version 1; its items gain the new kind
top_voice_accent only for songs with an accented chord top (the acceptance requires listing it). No other written byte changes.

## Project Structure

- include/midigenesis/pianoroll/expression.h, src/pianoroll/expression.cpp: `rampLine`
- src/gui/expression_lane.cpp/.h: Shift-drag ramp
- src/export/musicxml_import.cpp: `<rights>`
- include/midigenesis/export/package.h, src/export/package.cpp: `dropAudibility`, `exportDropClassLines`, `exportReportRows`,
  `RegisterCheck`/`registerCheck`, top_voice_accent drops in `toMusicXml`
- src/cli/main.cpp: `export_drop_class:` and `register_check:` lines in `exportOne`
- src/gui/mainwindow.cpp/.h, src/gui/export_assistant_dialog.cpp: rows and register line
- tests/export/export_owner_check.cpp, tests/export/independent_reader.cpp, tests/export/export_owner.cmake,
  tests/export/export_owner_register.cmake

## Phase 0/1

See research.md, data-model.md, contracts/report-and-ramp.md, quickstart.md. Post-design check: PASS.
