# Implementation Plan: MG-294 Instrument preview

**Branch**: `worktree-agent-abb196f9c6b703409` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Make the MG-098 optional FluidSynth path real without any link-time dependency. The core (`mg_core`) gains a
C function-pointer table describing the subset of the FluidSynth API that MidiGenesis calls, a
`FluidSynthBackend : SynthBackend` that renders a `Composition` through any table (mock, substitute or real), a
SoundFont inspector (RIFF `sfbk` header, size bound, SHA-256), approval matching against MG-098 manifests, the
instrument identity and the deterministic instrument-preview composition builder. The core performs no OS calls
beyond file reads. The service layer (`mg_qtsupport`) loads the library from an absolute user-configured path
with `LoadLibraryExW(LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS)`, resolves the entry
points, keeps the module alive through a shared pointer, persists the backend settings and the user-local
approval manifest, and resolves the backend with a reason (oscillator fallback). `PreviewPlayer` accepts a
backend. The studio gets an "Instrument preview" dock with preview and backend-settings controls. Tests use a
mock table (core), a substitute DLL `fake_fluidsynth.dll` built from original code (service and GUI), and an
opt-in `real_fluidsynth.render` test (label `real-fluidsynth`). A Qt-side tool renders the real evidence.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (Debug, Release), core-only preset

**Primary Dependencies**: mg_core (`exporter::SynthBackend`, `schedule`, `renderWav`, `audio::*`, `sha256Hex`, `Json`, `midi::readFileBytes`, `writeFileAtomic`); Qt 6 Core/Multimedia/Widgets at the service/studio boundary; Win32 `LoadLibraryExW`/`GetProcAddress`/`FreeLibrary` in `mg_qtsupport` only. FluidSynth 2.x C API (runtime only, user-installed; verified with 2.6.3)

**Storage**: QSettings keys `audio/fluidsynthLibrary`, `audio/soundFont`, `audio/fluidsynthGain`; user-local manifest `<AppDataLocation>/soundfonts.json`

**Testing**: QtTest `test_fluidsynth_backend` (unit, mock table), `test_fluidsynth_loader` (qt, substitute DLL), `test_instrument_preview` (gui); core-only `fluidsynth_core_check`; opt-in `real_fluidsynth.render` (cache vars `MIDIGENESIS_FLUIDSYNTH_LIBRARY`, `MIDIGENESIS_SOUNDFONT`, `MIDIGENESIS_SOUNDFONT_MANIFEST`; label `real-fluidsynth`)

**Target Platform**: Windows 11 x64

**Project Type**: library + desktop app + test tooling

**Performance Goals**: phrase preview renders in under 1 s for the oscillator; SoundFont fingerprint computed once per (path, size, mtime)

**Constraints**: no network; no downloads; nothing bundled; build and default tests without FluidSynth; deterministic preview notes; DLL search restricted to the library's own directory and system directories

**Scale/Scope**: SoundFont size bound 1 GiB; render bound reuses `RenderOptions::maxSeconds`

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | MSVC/CMake presets, Qt only outside mg_core; no new build-time dependency | PASS |
| II Offline deterministic core | Core has no Qt/OS loader/network; loader in service layer; preview notes deterministic | PASS |
| III Modular engines, safe optional integrations | FluidSynth optional, runtime-loaded from user path, oscillator fallback with reason, approval by SHA-256 | PASS |
| IV MIDI correctness | Same `schedule()` events as the oscillator; mute/solo identical; channel/program per track | PASS |
| V Test-first evidence | Red build log `.autonomy/evidence/MG-294/red-phase-build.log` before implementation | PASS |
| VI Honest quality | Real renders record measured numbers only; audibility and speaker check pending human | PASS |
| VII Provenance, license | License review in docs/licenses; FluidSynth LGPL-2.1+ user-installed, dynamically loaded, not distributed; SoundFont MIT, not distributed; substitute DLL is original code | PASS |

Post-design re-check: PASS (arch rules: core-no-qt, core-no-network, service-no-studio unchanged; threat surface: no process or network patterns added).

## Project Structure

```text
include/midigenesis/export/fluidsynth.h        # new: FluidApi table, config, SoundFont inspect/approve, backend, identity, preview
src/export/fluidsynth.cpp                      # new
include/midigenesis/export/package.h           # chooseBackend reason text updated (MG-098 fallback kept)
src/export/package.cpp
include/midigenesis/qt/fluidsynth_loader.h     # new: FluidSynthLibrary, AudioBackendSettings, resolveBackend, user manifest
src/qt/fluidsynth_loader.cpp                   # new
include/midigenesis/qt/playback.h, src/qt/playback.cpp   # load(c, opt, backend)
src/gui/instrument_preview.h/.cpp              # new dock panel
src/gui/mainwindow.h/.cpp                      # dock wiring
tests/unit/test_fluidsynth_backend.cpp         # new (mock table)
tests/qt/test_fluidsynth_loader.cpp            # new (substitute DLL + negative)
tests/gui/test_instrument_preview.cpp          # new
tests/core_standalone/fluidsynth_check.cpp     # new (core-only preset)
tests/tools/fake_fluidsynth.cpp                # new: substitute DLL (+ incomplete variant)
tests/tools/fluidsynth_tool.cpp                # new: real render evidence tool
tests/CMakeLists.txt                           # appended MG-294 block
docs/licenses/{dependencies.json,review-register.md,THIRD_PARTY_NOTICES.md}
docs/guides/instrument-preview.md              # new user guide
docs/research/round2-musical-intelligence.md   # MG-294 note
```

**Structure Decision**: extends existing modules; one new dock in the studio; no new top-level projects.

## Complexity Tracking

None.
