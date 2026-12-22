# Implementation Plan: Bundle manifest names the renderer, SoundFont and versions (MG-3483)

**Branch**: `feat/r7-g090-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3483-mg-3483-bundle-renderer-identity/spec.md`

## Summary

The production bundle's manifest preview entry (`audio`) gains a `renderer` object (renderer name, renderer version,
SoundFont name, SHA-256 and file version) whenever the preview is made by a backend that plays a SoundFont, and the
existing bundle check (`checkBundleFiles`, MG-2609) refuses a bundle whose manifest lists the MG-3522 SoundFont record
but has no complete renderer entry, or an entry that disagrees with the record. Oscillator bundles stay byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang dev platforms)

**Primary Dependencies**: none new; mg_core only (Qt-free)

**Storage**: bundle folder files (manifest.json, preview.wav, preview.wav.soundfont.json)

**Testing**: CTest `export.bundle_safety` (mg_core_tests program bundle_safety_check, outcome lines compared with the
hand-typed expected.txt); `unit.render_evidence` style test backends for the fake SoundFont

**Target Platform**: Windows x64 of record; Linux and macOS dev

**Project Type**: desktop app with a Qt-free core library

**Performance Goals**: reading the SoundFont version reads at most 4 KiB of the file header

**Constraints**: oscillator and no-sound bundle bytes unchanged; MG-3522 record schema unchanged; MIDI bytes unchanged;
no new dependency or download; no real FluidSynth or SoundFont in tests

**Scale/Scope**: about 120 changed lines in src/export and include/midigenesis/export, plus test cases

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: plain C++/CMake, no new tool. PASS
- II Offline deterministic core: deterministic JSON, no time stamp, Qt-free. PASS
- III Optional integrations: FluidSynth stays optional and user-installed; the version is read through the existing
  loaded API. PASS
- IV Verified MIDI correctness: MIDI export untouched; goldens unchanged. PASS
- V Proportionate verification: one targeted test program extended with planted faults. PASS
- VI Honest claims: the entry records what was used, no quality claim. PASS
- VII Provenance and licences: improves provenance of rendered audio; no licence text change. PASS

Post-design re-check: PASS (no violations, Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/3483-mg-3483-bundle-renderer-identity/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/bundle-renderer-entry.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/export/package.h      # SoundFontUse.version, SynthBackend::rendererVersion(), checkBundleFiles doc
include/midigenesis/export/fluidsynth.h   # soundFontFileVersion(path); FluidSynthBackend::rendererVersion override
src/export/fluidsynth.cpp                 # the SF2 ifil reader; soundFont() fills the version
src/export/package.cpp                    # writes audio.renderer; checkBundleFiles renderer rule
tests/export/bundle_safety/bundle_safety_check.cpp, expected.txt  # new cases r1..r6
```

**Structure Decision**: all changes stay in the existing export module and its existing test program.

## Design notes

- `SoundFontUse` gains `std::string version = "unknown"` as a fourth member; existing three-value aggregate
  initialisations keep compiling. The MG-3522 record does not write it (schema unchanged).
- `SynthBackend::rendererVersion()` is a new virtual with default `"unknown"`; `FluidSynthBackend` returns `version()`.
- `soundFontFileVersion(path)`: reads up to 4096 bytes; requires `RIFF....sfbk`, then a `LIST` chunk of type `INFO`,
  then walks its sub-chunks for `ifil` of size 4; returns "<major>.<minor two digits>" or `unknown`.
- The renderer version text is cut at 64 bytes (UTF-8 safe) before it is written.
- Check rule, only when the manifest's `files` lists `preview.wav.soundfont.json` (and after the hash loop, so the
  record bytes are known to be the exported ones): parse the record; require `audio.renderer` with string fields
  `name`, `version`, `soundfont.name`, `soundfont.sha256`, `soundfont.version`; require renderer name, SoundFont name and
  SHA-256 equal to the record's. Failures use `bundle.changed` with "manifest.json: ..." messages.

## Complexity Tracking

None.
