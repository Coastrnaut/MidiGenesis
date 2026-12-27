# Implementation Plan: ABC octave clefs, header value places and large files (MG-4064)

**Branch**: `fix/recheck-import-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three small changes on the `midigenesis mgl import` path: (1) the ABC reader refuses any `V:` word ending in `+8` or `-8`
(with or without `clef=`) before it can be counted as a left-out setting; (2) the note table keeps the place of the
metre, tempo and key fields, and the import puts that place on a refusal the plan's header checks give; (3) `mgl import`
checks the file size against the import limit before it reads the text.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: none new; mg_core stays Qt-free
**Storage**: n/a
**Testing**: tests/core_standalone/note_import_check.cpp (mg_core_tests, test `backlog.cap_0220.ac01_abc_json_import_via_mgl`)
and a new script tests/cli/mgl_import_abc_clef.cmake registered as `cli.mgl_import_abc_clef_octave` in tests/mgl/CMakeLists.txt
**Target Platform**: Windows x64 (Linux and macOS through CI)
**Project Type**: library (mg_core, src/mgl) plus command line (src/cli)
**Performance Goals**: a file above 1 MiB is refused from its size without being read
**Constraints**: imports accepted today give the same plan text (FR-005); MG-1600's gated spec folder is not edited
**Scale/Scope**: about 40 lines of product code in three files

## Constitution Check

- Qt-free core: src/mgl/abc_reader.cpp, note_import.cpp, note_table.h are mg_core and gain no Qt or network use. PASS.
- Offline default: no provider or network. PASS.
- No copied music: test tunes are written for the test. PASS.
- Exported MIDI bytes and goldens: unchanged for accepted inputs (FR-005, checked by cli.mgl_import and the core case). PASS.
- Spec Kit: one folder, full workflow. PASS.

## Project Structure

```text
src/mgl/abc_reader.cpp        voice(): octave-word check before the clef and layout checks; header fields keep their place
src/mgl/note_table.h          NoteTable: meterPlace, tempoPlace, keyPlace, ppqPlace (SourcePlace)
src/mgl/note_import.cpp       readNoteList: places "/meter", "/tempo", "/key", "/ppq"; placeOf(): "/meters", "/tempos", "/key", "/ppq" paths
src/cli/mgl_cli.cpp           cmdImport: size check before readInput
tests/core_standalone/note_import_check.cpp   checkOctaveClefAndHeaderPlace()
tests/cli/mgl_import_abc_clef.cmake            command-line test (user's way)
tests/mgl/CMakeLists.txt                       registration
docs/mgl/README.md                             import paragraph
```

## Goldens

No accepted input changes: the octave words were refused or (bare form) wrongly accepted; no committed ABC input has a
bare octave clef (checked in T001). Header places change only refusal text. The size check changes only when a file is
above 1 MiB, which was already refused.

## Complexity Tracking

None.
