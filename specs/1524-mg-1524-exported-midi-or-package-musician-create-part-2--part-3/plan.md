# Implementation Plan: The export writes the song as LilyPond and ABC notation

**Branch**: `feat/w1-g021-export` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free writer `exporter::toTextNotation(c)` turns a song into one model of notation voices (pitched parts, split into voices that
play one note at a time, on a sixteenth grid, split and tied at bar lines) and prints it twice: as ABC and as LilyPond. The bundle
export writes `score.abc` and `score.ly` when `BundleOptions::textNotation` is set; `midigenesis export --text-notation` sets it and
prints the `text_notation:` line. Default off, so bundles keep their bytes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (`TimeMap`, `exportBundle`); the product ABC reader `mgl::importSong(text, ImportFormat::Abc)` for the test
**Storage**: two text files in the bundle folder
**Testing**: `backlog.cap_0173.ac03_export_lilypond_and_abc` (CMake script: CLI export, `mg_core_tests notation_text_check` for
ABC read-back and the LilyPond structural check, LilyPond engraving when `find_program(lilypond)` finds it at configure time)
**Target Platform**: Windows x64 record; Linux/macOS development
**Project Type**: library + CLI
**Performance Goals**: linear in notes; under 1 s for a 10,000-note song
**Constraints**: Qt-free, deterministic (no time stamps, no paths in the files), default bundle unchanged, no download
**Scale/Scope**: 1 header, 1 source, 2 call sites (package.cpp, CLI), 1 test program, 1 test script

## Constitution Check

- II deterministic core: same song gives the same bytes; no clock. PASS
- III optional integrations: LilyPond is optional and only used by the test when installed; never downloaded. PASS
- IV verified correctness: ABC read back with the product reader and compared note by note; LilyPond engraved when available,
  structural check otherwise, named in the output. PASS
- VI honest: the test prints which LilyPond check ran. PASS
Post-design: PASS.

## Project Structure

```text
include/midigenesis/export/notation_text.h   TextNotation, toTextNotation
src/export/notation_text.cpp                 voices, grid, ties, ABC and LilyPond printers
include/midigenesis/export/package.h         BundleOptions::textNotation, BundleResult::textNotation (report)
src/export/package.cpp                       writes score.abc and score.ly when asked
src/cli/main.cpp                             --text-notation flag, text_notation: line, usage text
tests/core_standalone/notation_text_check.cpp   abc / ly modes
tests/cli/export_text_notation.cmake          the AC test
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt   registration
```

**Structure Decision**: one writer in the export module, used by the bundle.

## Complexity Tracking

None.
