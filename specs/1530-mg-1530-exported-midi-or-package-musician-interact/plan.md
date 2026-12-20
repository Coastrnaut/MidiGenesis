# Implementation Plan: MG-1530 cadential section endings, export plan proof, track loss preview, loss summary

**Branch**: `feat/w1-export-owner` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

AC-1: an opt-in post-pass in `gen::composeSong` (src/generators/song.cpp), `ComposeRequest::boundaryMelody`, run after the
lyric step and before channel assignment and the final-chorus lift; it moves each section's last lead note to the nearest
chord tone and holds it to the section end (removing it and retrying the previous note when that is still not longer than
the median). The request JSON (`requestToJson`/`requestFromJson`, src/export/package.cpp) carries `boundaryMelody` only when
on; the song records `melody_endings=boundary`; `midigenesis generate --boundary-melody` (src/cli/main.cpp) sets it.
AC-2: proven on the existing MG-524 guided export (`planAssistantExport` / `runAssistantExport`, src/export/export_assistant.cpp).
AC-3: `exporter::trackLossPreview` (new, Qt-free, src/export/export_assistant.cpp) and two labelled lists in the guided
export dialog (src/gui/export_assistant_dialog.cpp). AC-4: `exporter::summarizeLosses(const ExportDropReport&)` (package.h,
package.cpp), printed by `exportOne` (src/cli/main.cpp) and named in `MainWindow::exportBundleTo` (src/gui/mainwindow.cpp).

## Technical Context

**Language/Version**: C++20 (MSVC), CMake
**Primary Dependencies**: mg_core (generators, export); Qt Widgets only for the dialog and window text
**Testing**: CTest; one mg_core_tests program tests/export/export_owner_check.cpp (modes per AC), registered in
tests/export/export_owner.cmake, included from tests/CMakeLists.txt; the CLI line is checked by running the CLI from the same
cmake file
**Target Platform**: Windows x64 (Linux, macOS dev)
**Performance Goals**: none beyond existing (one linear pass per section)
**Constraints**: mg_core stays Qt-free; songs without the mode and every bundle keep their bytes; offline
**Scale/Scope**: 4 ACs, about 300 lines of product code

## Constitution Check

- II Local-first, deterministic: the post-pass is deterministic (no random draws); offline. PASS
- IV Verified MIDI correctness: endings and re-realisation hash checked; export bytes unchanged. PASS
- V Proportionate verification: one test per AC, planted songs with known answers. PASS
- Qt-free core: new logic in src/generators and src/export (mg_core); the GUI only shows text. PASS
- Fixture hashes: no existing output changes (mode default off; summary is a new stdout line only). PASS

## Project Structure

- include/midigenesis/generators/song.h, src/generators/song.cpp: `boundaryMelody`, `ComposeReport` note, `applyBoundaryEndings`
- src/export/package.cpp: request JSON field; `summarizeLosses`; include/midigenesis/export/package.h
- include/midigenesis/export/export_assistant.h, src/export/export_assistant.cpp: `TrackLossPreview`, `trackLossPreview`, `trackLossPreviewLines`
- src/gui/export_assistant_dialog.cpp/.h: preview list widget `exportLossPreview`
- src/cli/main.cpp: `--boundary-melody`; `export_summary:` line
- src/gui/mainwindow.cpp: three counts in the bundle export message
- tests/export/export_owner_check.cpp, tests/export/export_owner.cmake, tests/CMakeLists.txt

## Phase 0/1

See research.md, data-model.md, contracts/boundary-and-loss.md, quickstart.md. Post-design check: unchanged, PASS.
