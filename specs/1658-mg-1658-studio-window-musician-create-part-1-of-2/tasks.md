# Tasks: Audio level per bar beside the MIDI energy proxies

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/audio-level.md](contracts/audio-level.md)
**Tests**: requested by the spec (SC-003).

## Phase 1: Setup

- [X] T001 Confirm src/export/*.cpp, src/gui/*.cpp and tests/gui/test_*.cpp are globbed, so new files need only a reconfigure

## Phase 2: Foundational

- [X] T002 Declare `BarAudioLevel` (bar, dbfs >= -96, silent), `AudioLevelMeasurement` (backend, soundFont, options, bars, settingsText()), `kAudioLevelCaption`, `barAudioLevels`, `measureAudioLevel` in include/midigenesis/export/audio_level.h
- [X] T003 Implement `barAudioLevels` (bar start/end seconds from the tempo map, RMS over all channels, 20*log10, floor -96, bars 0..max(last note bar, last section end)-1) in src/export/audio_level.cpp

## Phase 3: User Story 1 - audio level per bar (P1)

**Independent test**: slots `levelsPerBar`, `viewBesideEnergyCurve`, `refusesWithoutSoundFont`.

- [X] T004 [US1] Implement `measureAudioLevel` in src/export/audio_level.cpp: refuse `audio_level.no_soundfont` unless `available()` and `soundFont()`; render with `respectMute = false`; `audio_level.render_failed` on render error; fill backend (`nameFor`), SoundFont, options, bars; `settingsText()` per the contract
- [X] T005 [US1] Write tests/gui/test_audio_level.cpp slot `levelsPerBar`: a stand-in SoundFont backend renders a constant amplitude per bar (0.5, 0.25, silence, 0.1) at a tempo with one change; each level within 0.05 dB of 20*log10(amplitude), the silent bar flagged; settings text and caption exact
- [X] T006 [US1] Create src/gui/audio_level_view.h/.cpp (`audioLevelView`; caption, `audioLevelMeasure` button, settings, status, painted `audioLevelCurve`, `audioLevelList`; backend provider; render on the button only; "Out of date..." on song change; accessible names)
- [X] T007 [US1] In src/gui/studio_shell.cpp (own MG-1658 block) wrap the `dockEnergyCurve` widget in a horizontal splitter with the Energy curve panel first and the `AudioLevelView` beside it; provider = the instrument preview's backend
- [X] T008 [US1] Write slots `viewBesideEnergyCurve` (studio2 window: dockEnergyCurve still holds the EnergyCurvePanel and the AudioLevelView side by side; with the stand-in backend, Measure lists one line per bar and the caption; a song edit marks it out of date without rendering) and `refusesWithoutSoundFont` (oscillator backend: zero renders, refusal text) in tests/gui/test_audio_level.cpp

## Phase 4: Polish

- [X] T009 Register `backlog.cap_0237.ac01_audio_level_per_bar` = `mg_studio_tests test_audio_level levelsPerBar viewBesideEnergyCurve refusesWithoutSoundFont` (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen ENVIRONMENT) in tests/qt/CMakeLists.txt
- [ ] T010 Reconfigure, build `mg_studio_tests` through the build token, run `backlog\.cap_0237\.ac01|test_energy_curve` offscreen through the test token; pass

## Dependencies

T001 -> T002 -> T003 -> T004 -> (T005, T006) -> T007 -> T008 -> T009 -> T010.

## Implementation strategy

Single story; MVP = all of US1.
