# Implementation Plan: Audio level per bar beside the MIDI energy proxies

**Branch**: `feat/g-studio-window` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core (export module): `exporter::barAudioLevels(song, buffer)` turns a render into per-bar RMS dBFS on the
song's tempo map, and `exporter::measureAudioLevel(song, backend, options)` refuses unless the backend plays an approved
SoundFont, renders a copy of the song with every track audible, and returns the levels with the backend name,
SoundFont and settings. GUI: a new `AudioLevelView` (src/gui/audio_level_view.*) with the caption, a "Measure audio
level" button, the settings line, a painted curve and a text list; `StudioShell` (own MG-1658 block) puts it beside the
Energy curve panel in the same dock (horizontal splitter) and gives it the instrument preview's backend. The Energy
curve panel files are not edited.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the view only
**Primary Dependencies**: export (SynthBackend, RenderOptions, meters `toDbfs`, `kMeterFloorDbfs`), core TimeMap
**Testing**: new tests/gui/test_audio_level.cpp with a stand-in SoundFont backend (fixed amplitude per bar);
`backlog.cap_0237.ac01_audio_level_per_bar` = `mg_studio_tests test_audio_level levelsPerBar viewBesideEnergyCurve refusesWithoutSoundFont`
**Constraints**: mg_core Qt-free; offline; render only on the explicit command; no download of FluidSynth or SoundFonts.

## Constitution Check

- Qt-free core and offline default: pass (export module, no network).
- No fabricated listening and metrics as descriptions: the caption says what the number is not. Pass.
- Proportionate verification: one test file, three slots. Pass.

## Project Structure

```text
include/midigenesis/export/audio_level.h   # BarAudioLevel, AudioLevelMeasurement, barAudioLevels, measureAudioLevel
src/export/audio_level.cpp
src/gui/audio_level_view.h/.cpp            # the view
src/gui/studio_shell.cpp                   # MG-1658 block: splitter in dockEnergyCurve
tests/gui/test_audio_level.cpp
tests/qt/CMakeLists.txt                    # registration
```

## Complexity Tracking

None. Post-design re-check: unchanged, all pass.
