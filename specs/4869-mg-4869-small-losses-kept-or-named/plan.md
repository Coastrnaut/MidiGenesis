# Implementation Plan: Small losses of an import, a chart and a restore are kept or named

**Branch**: `feat/mg-4868-4870-files-true` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4869-mg-4869-small-losses-kept-or-named/spec.md`

## Summary

`openSong` decodes UTF-16 texts and names five losses when the caller is the person's own import. `writeSmf` writes a long gap in steps.
`chart-import` reads its names through the same decoder and lists the names it changed. The chart reader checks each number, MusicXML
leaves out forbidden characters, and one name check stands before `restore`, `create` and `import`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `openSong`, `smfToComposition`, `writeSmf` (mg_core), `importMidi` and `Reader` (chart), `compositionToMusicXml`,
`checkTarget` (restore)

**Storage**: none new

**Testing**: CTest: one core check over made-up files, one CMake script over the real `midigenesis` and `midigenesis_ws`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line and studio over a core library

**Performance Goals**: none new; one pass over the events of the file in the person's own import

**Constraints**: stored songs, golden files, protected hashes and every reading for analysis stay byte for byte; mg_core without Qt

**Scale/Scope**: 11 faults, about 10 source files

## Constitution Check

- II, offline and deterministic: no connection; the same file gives the same lines. Pass.
- IV, verified MIDI correctness: long gaps are kept, other bytes stay. Pass.
- V, proportionate verification: a plant for each fault. Pass.
- Qt-free core: all changes but those in the `midigenesis_ws` commands lie in mg_core. Pass.

Checked again after the design: no change.

## Design

1. `include/midigenesis/core/text.h`: `utf16Text(bytes)` gives UTF-8 for UTF-16 with a mark, or with a zero in every second byte; else
   nothing. `looksShiftJis(bytes)`: not valid UTF-8, readable as Shift JIS, and with a kana lead byte (0x82, 0x83) or two double-byte letters in a
   row. `fileText(bytes)` = `utf16Text` or `readableText`.
2. `src/midi/song_open.cpp`, only with `OpenOptions::keepFileSounds` (MG-4868's switch for the person's own import and export): UTF-16 texts of names,
   markers, title and copyright are decoded in the read file before `smfToComposition`; then the lines of the contract are added. The key line follows the
   writer's table (up to 5 flats and 6 sharps); the test compares it with a written file for every signature. `isImportLoss` and `isOpenNote` get the codes.
3. `src/midi/smf.cpp`: `writeSmf` writes a gap above 0x0FFFFFFF as steps of 0x0FFFFFFF with an empty text event (FF 01 00) each. `readTrack` takes a step out again
   when a further delta follows, so every reader is served and writing the read file gives the same bytes.
4. `src/mgl/chart_import.cpp`: track names and markers are decoded where they are read. `cleanName` stays; a name that differs from the
   trimmed original is added to `names_changed` of the report, which is there only when it isn't empty. `src/cli/main.cpp` says the number.
5. `src/mgl/chart_reader.cpp`: `whole(text)` for every number that becomes an `int`, and the same limit in `number()`; `advance` and `put`
   refuse more than 1,000,000 steps.
6. `src/export/package.cpp`: `xmlEscape` reads through `readableText` and leaves out characters that XML 1.0 forbids.
7. `include/midigenesis/core/paths.h`: `nameTheSystemChanges(path)`: the first name of the path that the system would change, or nothing. Asked by
   `checkTarget` (`ws.restore.target`), `cmdCreate` and `cmdImport` (`ws.cli.name`), before anything is made.

## New wording for the owner

See [contracts/lines.md](contracts/lines.md).

## Project Structure

```text
include/midigenesis/core/{text,paths}.h  include/midigenesis/midi/{smf,song_open}.h
src/midi/{smf,song_open}.cpp  src/mgl/{chart_import,chart_reader}.cpp  src/export/package.cpp  src/workspace/restore.cpp
src/cli/main.cpp  src/cli_ws/ws_cli.cpp
tests/core_standalone/small_losses_check.cpp  tests/cli/small_losses.cmake  # both new
docs/cli/README.md
```

## Complexity Tracking

None.
