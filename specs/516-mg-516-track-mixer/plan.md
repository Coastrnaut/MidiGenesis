# Implementation Plan: MG-516 Track mixer

**Branch**: worktree branch (spec dir `516-mg-516-track-mixer`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

- **Core** (mg_core): `include/midigenesis/export/mixer.h` and `src/export/mixer.cpp` provide:
  - `midiVolumeOf` and `midiPanOf`
  - `setMidiVolume` and `setMidiPan` (tick-0 CC7/CC10 upsert or remove; refused on locked tracks; values -1..127)
  - `setTrackMute` and `setTrackSolo`
  - `PreviewStrip`, `PreviewMix` (`neutral`, `key`)
  - `Audibility` and `audibility(c, track, mix)`, implementing the FR-001 rule
  - `applyPreviewMix` (a render copy with preview mutes and velocity trims)
- **GUI**: `src/gui/track_mixer.{h,cpp}` adds `TrackMixerPanel`. It has a legend (`mixerLegend`), a table (`mixerTable`) with one row per track (Mute, Solo, State text, MIDI volume, MIDI pan, Trim dB, Preview mute; per-row widgets carry accessible names), a reset button (`mixerResetPreview`) and a status label (`mixerStatus`). Song edits use `StudioDocument::apply` (the MG-327 seam). Preview edits emit `previewMixChanged`. Rebuilds are queued, so no cell widget is deleted inside its own signal.
- **MainWindow**: dock `trackMixerDock`, View action `actionTrackMixer`, accessor `trackMixer()`. `togglePlayback` renders `applyPreviewMix(doc, mix)` under the content key `"song|" + mix.key()`, and `previewMixChanged` invalidates the song in the transport.
- The UX inventory, capability map and GUI extractor are updated.

## Technical Context

**Language/Version**: C++20 /W4 /WX, Qt 6 Widgets
**Testing**:
- `tests/unit/test_mixer.cpp`: the 64-combination audibility truth table; a solo render sample-identical to the mute render; CC upsert, remove and locked refusal; MIDI export round trip with CC7/CC10 present and muted tracks kept; `applyPreviewMix` leaves the input unchanged and is absent from the project JSON; key stability
- `tests/core_standalone/mixer_check.cpp`
- `tests/gui/test_track_mixer.cpp` (RUN_SERIAL): dock and names; one undo step per song edit and none per preview edit; state texts; Play renders with the preview mix; preview change invalidates the song; locked MIDI volume refused
**Constraints**: no change to existing render outputs (the oscillator keeps ignoring CC7/CC10), and no schema change (mute and solo exist already; CC events exist already).

## Constitution Check

- II: Qt-free rules. Pass.
- IV: MIDI correctness. The CC7/CC10 numbers come from the MIDI Association CC table (S150), with an export round-trip test. Pass.
- VI: honest legend about what the oscillator ignores. Pass.

## Project Structure

```text
include/midigenesis/export/mixer.h, src/export/mixer.cpp (new)
src/gui/track_mixer.{h,cpp} (new); src/gui/mainwindow.{h,cpp}
tests/unit/test_mixer.cpp, tests/core_standalone/mixer_check.cpp, tests/gui/test_track_mixer.cpp
scripts/ux_gui_inventory.py (only if the extractor needs a rule), docs/round3/ux/*
docs/round3/research/mg-516-track-mixer.md (S485, S150)
```
