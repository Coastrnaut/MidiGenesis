# Implementation Plan: A SoundFont approval follows the file's content

**Branch**: `feat/g003-privacy` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1347-mg-1347-privacy-provider-audio-render-and-preview-system-persist/spec.md`

## Summary

The SoundFont fingerprint memory in the Qt FluidSynth loader is trusted only when the file's path, size, modification
time, creation time and metadata-change time match and the fingerprint was taken more than 2 s after the file's
modification time (the "racy" window used by Git for the same problem). Otherwise the file is read and fingerprinted
again before the approval lookup, so a content swap resolves as `soundfont.unapproved`. A read counter lets the check
prove that a settled, unchanged file is not re-read. One new QtTest slot, registered under the record's test name,
repeats the swap 50 times.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)

**Primary Dependencies**: Qt 6 Core (QFileInfo times, QMutex), existing `exporter::inspectSoundFont` (Qt-free, unchanged)

**Storage**: user-local SoundFont manifest JSON (unchanged; never written by this feature)

**Testing**: QtTest (`test_fluidsynth_loader`) with the fake FluidSynth library and synthetic SoundFont files

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application (Qt support library `mg_qtsupport`)

**Performance Goals**: no extra full read for a settled unchanged file (SC-003)

**Constraints**: no network; mg_core untouched (Qt-free rule); manifest never written implicitly

**Scale/Scope**: one function in `src/qt/fluidsynth_loader.cpp`, one declaration in its header, one test slot, one
CTest registration

## Constitution Check

- I Native toolchains: C++/CMake only; the test is a CTest entry. PASS
- II Local-first, offline, deterministic core: no network; mg_core not touched; the check is deterministic (file times
  are set explicitly). PASS
- III Safe optional integrations: FluidSynth stays optional; the oscillator fallback is announced, never silent. PASS
- V Proportionate verification: one targeted check with a planted failure mode (skipping the content check). PASS
- VII Provenance and licence preservation: strengthens the licence-approval guard (approval bound to content). PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1347-mg-1347-privacy-provider-audio-render-and-preview-system-persist/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/soundfont-fingerprint.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/fluidsynth_loader.h   # soundFontFingerprintReads() declaration
src/qt/fluidsynth_loader.cpp                 # fingerprint(): trusted-memory rule
tests/qt/test_fluidsynth_loader.cpp          # revokeApprovalOnContentChange slot
tests/fluidsynth/CMakeLists.txt              # backlog.cap_0061.ac01_revoke_soundfont_approval_content_ch
```

**Structure Decision**: existing Qt support library and its existing test; no new files besides the spec folder.

## Complexity Tracking

None.
