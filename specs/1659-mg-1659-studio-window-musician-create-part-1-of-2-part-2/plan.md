# Implementation Plan: Exclusive solo in the track mixer

**Branch**: `feat/g-studio-window` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free `exporter::setExclusiveSolo(Composition&, StableId)` beside `setTrackSolo` (solo on for the track, off
for every other track; refusals `mixer.no_track` and `mixer.no_change`). The studio Track mixer gains
`TrackMixerPanel::setExclusiveSolo(track)`, which applies it through `StudioDocument::apply` as one undo step named
"Solo only this track", a button `mixerExclusiveSolo` that acts on the current row and a row context-menu item with the
same text. The State column needs no change: `exporter::audibility` already reports `SoloedElsewhere`.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI only)
**Primary Dependencies**: mg_core export mixer (`include/midigenesis/export/mixer.h`); `src/gui/track_mixer.*`
**Storage**: the song's track solo flags (already saved with the project)
**Testing**: `backlog.cap_0237.ac02_exclusive_solo_one_undo` = `mg_studio_tests test_track_mixer exclusiveSoloOneUndo`
(QT_QPA_PLATFORM=offscreen, timeout 300); the existing `test_track_mixer` slots stay green
**Target Platform**: Windows x64 (Linux, macOS development builds)
**Constraints**: mg_core stays Qt-free; mute, CC7/CC10, notes and preview values untouched.

## Constitution Check

- Qt-free core (Principle II): the new rule lives in src/export (mg_core). Pass.
- Studio 2.0 durable composition: the change goes through `StudioDocument::apply` (workspace bridge seam), one undo
  step, lock checks unchanged. Pass.
- Proportionate verification (Principle V): one offscreen acceptance slot plus the existing mixer slots. Pass.
- Offline: no change. Pass.

## Project Structure

```text
include/midigenesis/export/mixer.h   # setExclusiveSolo declaration
src/export/mixer.cpp                 # setExclusiveSolo
src/gui/track_mixer.h/.cpp           # setExclusiveSolo, button, context menu
tests/gui/test_track_mixer.cpp       # exclusiveSoloOneUndo slot
tests/qt/CMakeLists.txt              # registers the acceptance test
```

## Complexity Tracking

None. Post-design re-check: unchanged, all pass.
