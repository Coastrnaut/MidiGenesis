# Implementation Plan: Sounds from track names

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The MIDI reader reports which tracks name no program. One table turns words into a sound and a role. The mark is a metadata entry per track; the one function that writes MIDI files leaves marked
programs out. The audio preview reads the program of the track directly, so it plays the chosen sound. Every function that sets the instrument of a track calls one function,
which takes the mark away; so a choice counts whatever its number is.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: metadata entry `preview.sound.<track id>`

**Testing**: CTest `core.opened_song`, `midi.song_text`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core; unmarked songs byte-identical

## Constitution Check

I Qt-free core: pass. II deterministic: pass. III modules: no new edge. V test first: counterexamples for piano and unknown names: pass. VI honest results: remark: pass. VII privacy: no data: pass.

**Constitution Check, again with `/speckit-plan` on 2026-12-13, after the corrections:** I same code on all platforms, Qt only in the window: pass. II offline, same seed and same input give the same result: pass. III no new edge between modules: pass. IV one function writes all MIDI files and knows the mark: pass. V tests were written with a counterexample for each rule, not run in this phase: pass so far, proof at the final test run. VI the remark says that the app chose the sounds and what a player does without them: pass. VII no data leaves the machine, no new source: pass.

## Project Structure

```text
include/midigenesis/core/preview_sound.h, src/core/preview_sound.cpp   # the mark
include/midigenesis/midi/smf.h, src/midi/smf.cpp                       # report of tracks without a program; export
include/midigenesis/theory/opened_song.h, src/theory/opened_song.cpp   # words, sounds, roles; then the tuning of MG-3549
src/composer/song_text.cpp                                             # lanes without a SOUND program are marked
src/workspace/legacy_import.cpp, src/cli/main.cpp, src/gui/mainwindow.cpp   # opening
src/arrange/track_ops.cpp, src/generators/edit.cpp, src/export/instrument_browser.cpp, src/mgl/transaction.cpp,
src/orchestration/orchestrator.cpp, src/evolution/evolution.cpp, src/evolution/mutation_catalog.cpp   # choices of a person, an assistant or a search
src/gui/editors.cpp, track_manager_panel.cpp, instrument_browser.cpp, instrument_preview.cpp   # the same sound can be chosen; "none"
src/arrange/song_from_source.cpp, src/arrange/part_proposals.cpp, src/export/lane_export.cpp   # the mark goes with the track
tests/core_standalone/opened_song_check.cpp, tests/midi/song_text_check.cpp
```
