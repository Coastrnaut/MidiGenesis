# Tasks: Sound export records the SoundFont and its licence (MG-3522)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/soundfont-record.md, quickstart.md
**Tests**: requested by the spec's Independent Tests and SC-001..SC-004 (one Qt-free standalone check).

## Phase 1: Setup

- [X] T001 Register the Qt-free check `core.soundfont_record` (program `soundfont_record_check`, pass text "soundfont_record_check: OK") in tests/fluidsynth/CMakeLists.txt beside core.fluidsynth_standalone

## Phase 2: Foundational

- [X] T002 Add `struct SoundFontUse { name, sha256, licence }` and `virtual std::optional<SoundFontUse> soundFont() const` (default none) to `SynthBackend` in include/midigenesis/export/package.h; the oscillator keeps the default
- [X] T003 Add `std::string soundFontLicence` to `FluidSynthConfig` and override `soundFont()` in include/midigenesis/export/fluidsynth.h and src/export/fluidsynth.cpp: name = SoundFont file name only (no folder), sha256 = the backend's fingerprint, licence = the configured text
- [X] T004 Create include/midigenesis/export/soundfont_record.h and src/export/soundfont_record.cpp: `soundFontRecordText(use, rendererName, soundFileName, soundBytes)` per contracts/soundfont-record.md ("unknown" when empty or only white space; cut at 65536 bytes on a UTF-8 boundary with licence_truncated true; no path, no time stamp), `checkSoundFontRecord(text, soundBytes)` (soundfont_record.mismatch naming both hashes and sizes; soundfont_record.invalid), and `kSoundFontRecordSuffix = ".soundfont.json"`

## Phase 3: User Story 1 - record beside SoundFont sound (P1)

- [X] T005 [US1] In src/export/package.cpp `renderWav`: after writing the WAV, when the backend reports a SoundFont, write `<path>.soundfont.json` atomically (failure soundfont_record.io); the WAV bytes are unchanged
- [X] T006 [US1] In src/export/package.cpp `exportBundle`: when `audioBackend` reports a SoundFont, write `preview.wav.soundfont.json` through the bundle's writeText (listed in manifest files) right after preview.wav
- [X] T007 [P] [US1] Pass the approval's licence into FluidSynthConfig in src/qt/fluidsynth_loader.cpp (approval->license) and src/cli_ws/studio_host.cpp (entry->license); the listen packet's outputs are unchanged

## Phase 4: User Story 2 - wrong pair found (P1)

- [X] T008 [US2] tests/core_standalone/soundfont_record_check.cpp: record vs its own WAV passes; one changed byte gives soundfont_record.mismatch; non-JSON, wrong schema and missing sha give soundfont_record.invalid

## Phase 5: User Story 3 - oscillator unchanged (P1)

- [X] T009 [US3] In the same check: oscillator renderWav and an oscillator bundle write no `.soundfont.json`; the FluidSynth (mock) WAV equals the encoded direct render (SC-004); licence cases known, empty -> unknown, over 64 KiB -> cut; two equal renders give byte-identical records; the record holds no folder of the render path

## Phase 6: Polish

- [X] T010 Reconfigure, build Release through the build token, run `^core\.soundfont_record$` plus the quickstart regression set and `ctest --preset agent-ninja-product` (tests/ and CMake changed)

## Dependencies

T002 -> T003 -> T004 -> T005/T006 -> T008/T009; T007 after T003; T001 before T010. Stories share one test program.
MVP: Phases 1-3 with T008.

## Results (T010)

- `core.soundfont_record` plus 25 regression tests (fluidsynth, export, export assistant, instrument preview, bundle
  oracles, `listen.*`): 26/26 pass (build/t3522.log).
- `ctest --preset agent-ninja-product`: 2394/2395 pass; `test_campaign` failed once on its CPU-time check
  (`cpuUserSeconds + cpuKernelSeconds > 0`) under parallel load and passed when rerun alone. It does not touch any file
  this feature changed.
