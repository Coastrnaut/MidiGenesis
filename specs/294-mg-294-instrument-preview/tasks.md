# Tasks: MG-294 Instrument preview

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/fluidsynth-backend.md](contracts/fluidsynth-backend.md), [quickstart.md](quickstart.md)

**Tests**: test-first (constitution V).

## Phase 1: Setup

- [X] T001 Register the MG-294 block in tests/CMakeLists.txt: `fluidsynth_core_check` (core-only, every preset), substitute DLLs `fake_fluidsynth` and `fake_fluidsynth_incomplete` (SHARED, original code, tests/tools/fake_fluidsynth.cpp), `fluidsynth_tool` (Qt-side), `fluidsynth.tool_selftest`, and opt-in `real_fluidsynth.render` registered only when `MIDIGENESIS_FLUIDSYNTH_LIBRARY`, `MIDIGENESIS_SOUNDFONT` and `MIDIGENESIS_SOUNDFONT_MANIFEST` are set, label `real-fluidsynth` (FR-010)
- [X] T002 Write failing tests: tests/unit/test_fluidsynth_backend.cpp (mock table), tests/qt/test_fluidsynth_loader.cpp (substitute DLL, negatives), tests/gui/test_instrument_preview.cpp, tests/core_standalone/fluidsynth_check.cpp; record the red build in .autonomy/evidence/MG-294/red-phase-build.log (constitution V)

## Phase 2: Foundational

- [X] T003 Declare the core API in include/midigenesis/export/fluidsynth.h: `FluidApi` (required entries listed in data-model, `missing()`), `FluidSynthConfig` (gain "0.05..2.0 (default 0.6)"), `SoundFontInfo`, `InstrumentIdentity`, `PreviewRequest`, `FluidSynthBackend`, `inspectSoundFont` (bound "12..1 GiB bytes, `RIFF....sfbk`"), `findApproval`, `instrumentIdentity`, `makeInstrumentPreview` (FR-002, FR-003, FR-013)
- [X] T004 Implement `inspectSoundFont` and `findApproval` (approved entry, equal sha256 case-insensitive) in src/export/fluidsynth.cpp (FR-003)

## Phase 3: User Story 1 - Render with an approved SoundFont (P1)

- [X] T005 [US1] Implement `FluidSynthBackend::render` in src/export/fluidsynth.cpp: settings (sample rate, gain, reverb/chorus off, cpu-cores 1, polyphony 256), sfload, per-track program/bank on its channel, CC/pitch-bend control events, `schedule()` events with mute/solo as the oscillator, block rendering via write_float, tail, render bound, optional soft limiter; errors per contract (FR-005, US1 AC2, AC5)
- [X] T006 [US1] Update the MG-098 `chooseBackend` reason text in src/export/package.cpp to point at the runtime-loaded backend while keeping the oscillator fallback and historical assertions (FR-001)
- [X] T007 [US1] Implement tests/tools/fake_fluidsynth.cpp: exports the FluidSynth entry points with deterministic per-program sine voices (`fake-2.9.0` version string); `MG_FAKE_INCOMPLETE` build omits `fluid_synth_write_float` (FR-010)
- [X] T008 [US1] Implement `FluidSynthLibrary::load` (absolute path, `.dll`, regular file, `LoadLibraryExW` with DLL-load-dir + default dirs, resolve table, version >= 2, FreeLibrary on destruction), `AudioBackendSettings` load/save (`audio/fluidsynthLibrary`, `audio/soundFont`, `audio/fluidsynthGain`), user manifest path and `recordSoundFontApproval`, fingerprint cache, and `resolveBackend` with all reason codes in include/midigenesis/qt/fluidsynth_loader.h and src/qt/fluidsynth_loader.cpp (FR-002..FR-004)
- [X] T009 [US1] Add `PreviewPlayer::load(const Composition&, const audio::RenderOptions&, const exporter::SynthBackend*)` in include/midigenesis/qt/playback.h and src/qt/playback.cpp (FR-005)

## Phase 4: User Story 2 - Audition a track's instrument (P1)

- [X] T010 [US2] Implement `instrumentIdentity` and `makeInstrumentPreview` (phrase and excerpt modes, drum handling, program override, deterministic notes) in src/export/fluidsynth.cpp (FR-006, FR-013, US2 AC2-3)
- [X] T011 [US2] Implement the "Instrument preview" dock in src/gui/instrument_preview.h and src/gui/instrument_preview.cpp with controls and accessible names from the contract, preview/stop, apply program as one undo step respecting locks, backend settings and approval recording, status line (FR-006..FR-008, SC-005)
- [X] T012 [US2] Wire the dock into src/gui/mainwindow.h and src/gui/mainwindow.cpp (View menu entry, settings file, playback stop before preview, backend used for transport playback and WAV export) (FR-005, FR-007)

## Phase 5: User Story 3 - License review and real evidence (P1)

- [X] T013 [US3] Implement tests/tools/fluidsynth_tool.cpp: `selftest --library <fake>` and `render --library --soundfont --manifest --out [--pieces]` writing WAVs and report.json (versions, hashes, durations, peak/RMS, non-silent, identities, same-instrument flag) (FR-012, SC-004)
- [X] T014 [US3] Record FluidSynth (LGPL-2.1-or-later, dynamically loaded, user-installed, not distributed; SDL3 zlib and libsndfile LGPL inside the user's install) and FluidR3_GM (MIT) in docs/licenses/dependencies.json, docs/licenses/review-register.md and docs/licenses/THIRD_PARTY_NOTICES.md; keep scripts/sbom.py and governance checks passing (FR-009, FR-011, SC-006)
- [X] T015 [US3] Run the real render with the downloaded FluidSynth 2.6.3 and FluidR3_GM: 3 generated pieces plus previews; commit report and download manifest (no WAV/binaries) to .autonomy/evidence/MG-098/real-fluidsynth/ and .autonomy/evidence/MG-294/; record the speaker/listening check as pending human (FR-012, SC-004)
- [X] T016 [US3] Configure the opt-in test and run `ctest -L real-fluidsynth`; save the log in .autonomy/evidence/MG-294/ (FR-010)

## Phase 6: Polish

- [X] T017 [P] Write docs/guides/instrument-preview.md (install outside the repo, approval, settings, fallback reasons, limitations incl. non-ASCII paths, CLI stays oscillator) and update docs/guides/engines.md SoundFont line
- [X] T018 [P] Add the MG-294 note to docs/research/round2-musical-intelligence.md (FluidSynth API, release/package verification, S037/S038/S086 use)
- [X] T019 Run the native gate (Debug and Release `-j 16`, full Release suite without `real-fluidsynth`, core-only Debug) plus arch/threat/sbom checks; save logs under .autonomy/evidence/MG-294/

## Dependencies

T001-T002 → T003-T004 → US1 (T005-T009) → US2 (T010-T012) → US3 (T013-T016) → T017-T019. T007 precedes T008 tests; T015 needs T013 and the license review T014.

## Parallel examples

- T007 (substitute DLL) with T005 (core render): different files.
- T017 with T018.

## Implementation strategy

MVP = US1 with the mock and substitute library. Then the studio preview, then license review and real evidence, then docs and gate.

## Phase 7: Convergence

- [X] T020 Add exporter::channelProgramConflicts() in include/midigenesis/export/fluidsynth.h and src/export/fluidsynth.cpp (tracks sharing a channel with different programs) with a unit test, and list conflicts in the fluidsynth_tool report per Spec Edge Cases / FR-005 (partial)
- [X] T021 Add a View > Instrument preview action that shows and raises the instrumentPreviewDock in src/gui/mainwindow.cpp, covered in tests/gui/test_instrument_preview.cpp per T012 / FR-007 (partial)
