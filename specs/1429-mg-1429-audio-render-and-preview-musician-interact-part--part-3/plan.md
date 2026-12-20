# Implementation Plan: SoundFont under a non-ASCII path loads and plays in preview

**Branch**: `feat/g-audio-render` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1429-mg-1429-audio-render-and-preview-musician-interact-part--part-3/spec.md`

## Summary

MG-1429 makes the studio's SoundFont preview work from folders with non-ASCII names and gives a specific diagnostic when it cannot. The backend
resolution in the Qt audio service layer (`src/qt/fluidsynth_loader.cpp`) gains a list of lossless path spellings for the same file (as given in
UTF-8; on Windows also the 8.3 short path when pure ASCII and the ANSI code page spelling when it round-trips). The probe tries them in order;
the first that loads is handed to the renderer. When none loads for an existing, valid, approved file at a non-ASCII path, the resolution falls
back to the oscillator with `soundfont.path_encoding`. The renderer code in `src/export` (owned by a sibling branch) is not changed.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: Qt 6 Core (service layer only); run-time loaded FluidSynth entry-point table (`exporter::FluidApi`); Win32
`GetShortPathNameW`/`WideCharToMultiByte`/`MultiByteToWideChar` on Windows only. No new dependency.

**Storage**: N/A (reads the SoundFont and the approval manifest, as today)

**Testing**: QtTest `test_fluidsynth_loader` (mg_qt_tests) with the substitute library `fake_fluidsynth` (its `fluid_synth_sfload` opens the
path with `fopen`, i.e. the ANSI code page on Windows, exactly like an older FluidSynth build) and the header-only in-process mock
`tests/core_standalone/fluid_mock.h` with a new `refuseNonAscii` mode. New CTest name `qt.fluidsynth.non_ascii_soundfont_path`.

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop app (Qt Widgets studio) with a Qt-free core

**Performance Goals**: at most two extra probe attempts, only after a refusal on a non-ASCII path

**Constraints**: offline; no downloads; mg_core stays Qt-free; no edits under `src/export`; Windows outputs for ASCII paths byte-identical

**Scale/Scope**: one service function, one header addition, one test slot, one CTest registration

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: Windows code behind `_WIN32`; Linux/macOS keep the path as given. PASS
- II Local-first, Qt-free core: only `src/qt` changes; mg_core untouched. PASS
- III Safe optional integrations: FluidSynth stays optional and user-installed; fallback to the oscillator stays announced. PASS
- IV MIDI correctness: unaffected. PASS
- V Proportionate verification: substitute library and mock only; no claim of real FluidSynth or audible playback. PASS
- VI No unsupported claims: tests are named as substitute evidence. PASS
- VII Provenance and license: approval and fingerprint checks unchanged and run before any probe. PASS

Post-design re-check: PASS (no new public contract beyond one diagnostic code and two helper functions in the Qt service header).

## Project Structure

### Documentation (this feature)

```text
specs/1429-mg-1429-audio-render-and-preview-musician-interact-part--part-3/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/soundfont-load-diagnostic.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/fluidsynth_loader.h   # SoundFontSpelling, soundFontPathSpellings, chooseSoundFontSpelling
src/qt/fluidsynth_loader.cpp                 # spellings, probe loop, soundfont.path_encoding, renderer gets the loaded spelling
tests/core_standalone/fluid_mock.h           # refuseNonAscii mode (header-only mock)
tests/qt/test_fluidsynth_loader.cpp          # nonAsciiSoundFontPath slot
tests/fluidsynth/CMakeLists.txt              # CTest qt.fluidsynth.non_ascii_soundfont_path
```

**Structure Decision**: all behaviour sits in the Qt audio service layer next to the existing resolution; the exporter receives a plain
`std::string` path as before.

## Complexity Tracking

No constitution violations.
