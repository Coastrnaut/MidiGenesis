# Implementation Plan: Sounds from track names

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The MIDI reader reports which tracks name no program. One table turns words into a sound and a role. The mark is a metadata entry per track; the one function that writes MIDI files leaves marked
programs out. The audio preview reads the program of the track directly, so it plays the chosen sound.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: metadata entry `preview.sound.<track id>`

**Testing**: CTest `core.opened_song`, `midi.song_text`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core; unmarked songs byte-identical

## Constitution Check

I Qt-free core: pass. II deterministic: pass. III modules: no new edge. V test first: counterexamples for piano and unknown names: pass. VI honest results: remark: pass. VII privacy: no data: pass.

## Project Structure

```text
include/midigenesis/core/preview_sound.h, src/core/preview_sound.cpp   # the mark
include/midigenesis/midi/smf.h, src/midi/smf.cpp                       # report of tracks without a program; export
include/midigenesis/theory/opened_song.h, src/theory/opened_song.cpp   # words, sounds, roles; then the tuning of MG-3549
src/composer/song_text.cpp                                             # lanes without a SOUND program are marked
src/workspace/legacy_import.cpp, src/cli/main.cpp, src/gui/mainwindow.cpp
tests/core_standalone/opened_song_check.cpp, tests/midi/song_text_check.cpp
```
