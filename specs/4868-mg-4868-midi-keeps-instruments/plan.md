# Implementation Plan: MIDI import and export keep instruments and channels

**Branch**: `feat/mg-4868-4870-files-true` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4868-mg-4868-midi-keeps-instruments/spec.md`

## Summary

The import collects the sounds of the whole file in its report when the caller asks for it, and `completeOpenedSong` gives them to the parts.
`Track::sortEvents` keeps a bank select before its program change. `midigenesis_ws export` asks the channel plan when the parts come from
more than one port.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `smfToComposition`, `openSong`, `completeOpenedSong`, preview sounds (MG-3552), `exportMidiPlanned` (MG-3591),
`writeFilesTogether` (MG-4754)

**Storage**: none new; a part without a sound at tick 0 uses the existing `preview.sound.<id>` entry of the song's metadata

**Testing**: CTest: a core check over made-up and tracked MIDI files, a CMake script over the real `midigenesis` and `midigenesis_ws`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line and studio over a core library

**Performance Goals**: none new; one more pass over the program changes of the file, one over the controls of a part

**Constraints**: stored songs, golden files, protected hashes and every reading for analysis stay byte for byte; mg_core without Qt

**Scale/Scope**: 5 callers read the sounds of the file; 1 export command changes

## Constitution Check

- II, offline and deterministic: no connection; the same file gives the same song. Pass.
- IV, verified MIDI correctness: this feature repairs four losses and proves unchanged bytes for the rest. Pass.
- V, proportionate verification: a plant for each finding. Pass.
- Qt-free core: the change lies in mg_core, one option in the studio window. Pass.

Checked again after the design: no change.

## Design

1. `include/midigenesis/core/preview_sound.h`: `FileSounds { bool named; std::vector<FileSound> parts; }`, `FileSound { StableId track; int
   program; }`; -1 says "none before its first later program".
2. `include/midigenesis/midi/smf.h`: `ImportOptions::keepFileSounds` (default off) and `ImportReport::sounds` (`std::optional<FileSounds>`,
   filled only then). `smfToComposition` first notes the last tick-0 program for each port and channel (not for format 2). A part without its
   own tick-0 program gets an entry when it has notes and the channel has an opening sound, or when it has a late program. The song itself is
   the one of today. Channels with an opening sound and without a part: one line `import.program_unused`, an open note (no loss of sound).
3. `include/midigenesis/midi/song_open.h`: `OpenOptions::keepFileSounds`, passed on.
4. `completeOpenedSong(song, withoutProgram, const FileSounds* = nullptr)`: gives the programs; marks a part with -1 as preview sound, so that
   the export writes no program at tick 0. The role from the part's name is given as today. The remark counts only parts without any sound and
   says "the file names no sound for N parts" when the file names one somewhere. Without the third argument: today's behaviour and text.
5. Callers with the option on: `midigenesis_ws import`, `reimportMidi` and the draft re-import (`reimport_candidate.cpp`), which now read
   their own export with the same reader as the returned file, the studio window's import command, and `midigenesis export` through a new
   argument of `openSongForAnalysis`. `readLegacyMidiBytes` passes the report's sounds on.
6. `Track::sortEvents`: after the sort by tick, each tick after 0 in which a bank select (controller 0 or 32) stands before a program change
   is ordered "bank selects and programs as given, then the others by kind"; every other tick by kind as today.
7. `cmdExport` in `src/cli_ws/ws_cli.cpp`: `--ports N`. When a part has `sourcePort > 0` and its `channel` is still its `sourceChannel`,
   the bytes come from `exportMidiPlanned`; the refusal adds the number of ports that is enough. All files are checked (song folder, existing)
   and written with `writeFilesTogether`. Otherwise the code path of today.

## New wording for the owner

| Where | Text |
|---|---|
| import remark | `the file names no sound for 2 parts: 1 got a sound from its track name, 1 plays as piano` |
| import note | `the file sets instruments on channels that no part plays: 4, 5, port 2: 3; they are not kept` |
| export refusal | `[export.channels.needs_ports] the lanes need 2 ports ...; nothing was written; --ports 2 writes one file for each port` |
| `--ports` misuse | `--ports is for a MIDI file (--format mid)` |
| export result | `port 1: song-port1.mid (N bytes)`, one line for each file after the version line |

## Project Structure

```text
include/midigenesis/core/preview_sound.h  include/midigenesis/midi/{smf,song_open}.h  include/midigenesis/theory/opened_song.h
include/midigenesis/analysis/metrics_batch.h
src/core/score.cpp  src/midi/{smf,song_open}.cpp  src/theory/opened_song.cpp  src/analysis/metrics_batch.cpp
src/workspace/{legacy_import,midi_reimport}.cpp  src/orchestration/candidates/reimport_candidate.cpp
src/cli/main.cpp  src/cli_ws/ws_cli.cpp  src/gui/mainwindow.cpp
tests/core_standalone/file_sounds_check.cpp  tests/cli/midi_instruments_kept.cmake  # both new
docs/cli/README.md
```

## Complexity Tracking

None.
