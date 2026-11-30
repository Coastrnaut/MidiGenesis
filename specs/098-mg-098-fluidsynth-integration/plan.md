# Implementation Plan: MG-098 FluidSynth integration

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement parseSoundFontManifest and chooseBackend; models/manifests/soundfonts.json.

## Technical Context

**Language/Version**: C++20 / MSVC 19.51; CMake 4.4 (min 3.25)

**Primary Dependencies**: Qt 6.11.1 msvc2022_64 only where stated; mg_core uses STL only

**Storage**: N/A

**Testing**: CTest + QtTest

**Target Platform**: Windows 11 x64

**Project Type**: library + CLI + desktop app

**Performance Goals**: gate runtime under 10 minutes on the reference host

**Constraints**: offline, no personal paths, no unapproved downloads, deterministic where applicable

**Scale/Scope**: single feature increment

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Offline core | rendering/export in mg_core; playback and library in mg_qtsupport | PASS |
| IV Verified MIDI correctness | independent Python oracle over exported bundles | PASS |
| V Test-first evidence | red log .autonomy/evidence/MG-097/red-phase-build.log then green | PASS |
| VII Provenance | original synth; no SoundFonts/samples bundled; nothing downloaded | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/export/package.h
src/export/package.cpp
models/manifests/soundfonts.json
tests/unit/test_export.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
