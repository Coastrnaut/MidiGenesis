# Tasks: SoundFont under a non-ASCII path loads and plays in preview (MG-1429)

**Input**: design documents in `specs/1429-mg-1429-audio-render-and-preview-musician-interact-part--part-3/`
**Tests**: requested by the acceptance (test `qt.fluidsynth.non_ascii_soundfont_path`).

## Phase 1: Setup

- [X] T001 Add a `refuseNonAscii` flag to `FluidMockState`; `detail::sfload` returns -1 when it is set and the path has a byte above 127, in tests/core_standalone/fluid_mock.h

## Phase 2: Foundational

- [X] T002 Declare `struct SoundFontSpelling { QString label; std::string bytes; }`, `soundFontPathSpellings(const QString&)` and `chooseSoundFontSpelling(const exporter::FluidApi&, const QString&, const std::vector<SoundFontSpelling>&)` per contracts/soundfont-load-diagnostic.md in include/midigenesis/qt/fluidsynth_loader.h
- [X] T003 Implement `soundFontPathSpellings` in src/qt/fluidsynth_loader.cpp: first "as given" (UTF-8, native separators); Windows only and only for a path with a character above code 127: "short path" from `GetShortPathNameW` when non-empty and pure ASCII, then "system code page" from `WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS)` with no default char used and only if `MultiByteToWideChar(CP_ACP)` returns the exact original; drop duplicates

## Phase 3: User Story 1 - Preview with a SoundFont in a folder with accented letters (P1)

**Goal**: the first spelling that loads is probed and handed to the renderer. **Independent test**: `Klänge` SoundFont resolves to `fluidsynth.ok` with the substitute library and renders non-silent audio.

- [X] T004 [US1] Implement `chooseSoundFontSpelling` (probe each spelling with `exporter::probeSoundFont`, return the first accepted) in src/qt/fluidsynth_loader.cpp
- [X] T005 [US1] In `resolveFluid` replace the single probe by `chooseSoundFontSpelling(*api, s.soundFont, soundFontPathSpellings(s.soundFont))`; set `cfg.soundFontPath` to the chosen spelling's bytes; when the label is not "as given" append "loaded through the <label>" to `r.reason` (FR-008), in src/qt/fluidsynth_loader.cpp
- [X] T006 [US1] Add slot `nonAsciiSoundFontPath` part 1: approved SoundFont in a `Klänge` subfolder with `MG_FAKE_FLUIDSYNTH` resolves to `fluidsynth.ok` and renders peak > 0.001; spellings list starts with the UTF-8 path and has no duplicates; when the backend name/reason shows a non-default spelling was used, the reason says "loaded through the" (FR-008) and the renderer loaded that same spelling (FR-003), in tests/qt/test_fluidsynth_loader.cpp
- [X] T007 [US1] Register CTest `qt.fluidsynth.non_ascii_soundfont_path` running `mg_qt_tests test_fluidsynth_loader nonAsciiSoundFontPath` (RUN_SERIAL, TIMEOUT 600, offscreen environment) in tests/fluidsynth/CMakeLists.txt

## Phase 4: User Story 2 - Told why it failed (P2)

**Goal**: specific codes for encoding, missing and ASCII refusal. **Independent test**: the three failure fixtures each report their own code; only the encoding one mentions the character.

- [X] T008 [US2] In `chooseSoundFontSpelling`, when all spellings fail: non-ASCII path → `soundfont.path_encoding` with message "SoundFont <file> could not be loaded because its folder path contains the non-ASCII character '<c>' that this FluidSynth library cannot open; move it to a folder whose path uses plain letters"; ASCII path → the exporter's `soundfont.load_failed` unchanged, in src/qt/fluidsynth_loader.cpp
- [X] T009 [US2] Add slot part 2: mock with `refuseNonAscii` and only the UTF-8 spelling → `soundfont.path_encoding`, message names `ä` and the file, no "could not load the SoundFont" generic text; missing file under `Klänge` via `resolveBackend` → `soundfont.missing` without "non-ASCII"; ASCII FAILLOAD file approved → `soundfont.load_failed` without "non-ASCII", in tests/qt/test_fluidsynth_loader.cpp

## Phase 5: Polish

- [X] T010 Build `mg_qt_tests` (and fake_fluidsynth), reconfigure after the CMake change, run `qt.fluidsynth.non_ascii_soundfont_path|test_fluidsynth_loader|backlog.cap_0061|core.fluidsynth_standalone|core.soundfont_record` and fix failures

## Dependencies

T001 → T009; T002 → T003 → T004 → T005; US1 (T004-T007) before US2 (T008-T009); T010 last.
Parallel: T001 and T002 touch different files ([P]-safe in spirit; kept sequential for one agent).

## Strategy

MVP is US1 (preview plays from a non-ASCII folder). US2 adds the diagnostic in the same function.
