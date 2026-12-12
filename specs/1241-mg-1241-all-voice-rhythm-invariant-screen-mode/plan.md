# Implementation Plan: All-voice rhythm-invariant screen mode

**Branch**: `feat/mg-1241-1245-screen` (group) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1241-mg-1241-all-voice-rhythm-invariant-screen-mode/spec.md`

## Summary

Add a screen mode (`top` default, `all_voice`) to the one MG-669 report builder. In `all_voice` mode the builder asks
the shared MG-743 library (`representation(..., SimVoices::All)` over MG-687 voice lines) for the `interval` and
`contour` sets of the candidate and of each reference, and reports one entry per source and representation with the
reference-in-candidate containment and a hit flag. The studio command gains `--mode`; reference files are kept as
full songs so all their voices are screened.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); no new language.

**Primary Dependencies**: mg_core only (analysis: `originality_screen`, `similarity_representations`, `motif_search`;
`transform_suite` in tests). No Qt in the core or the CLI route.

**Storage**: None; the screen reads files and writes nothing.

**Testing**: CTest. New core check program `screen_modes_check` (runner mg_core_tests) with case `all_voice`
registered as `core.screen_all_voice`; CLI script `tests/cli/studio/screen/screen_modes.cmake` with case `all_voice`
registered as `cli.screen_all_voice`. Existing `core.r6_screen`, `cli.r6_studio_screen` (golden regenerated for the
added `mode` field), `mcp.r6_screen` and `cli.r6_studio_export_originality` keep passing.

**Target Platform**: Windows x64 of record; Linux and macOS through CI (no platform code).

**Project Type**: library + CLI.

**Performance Goals**: a song of 64 bars and 16 voice lines per track screens against 64 sources in well under one
second (exact set operations over sorted vectors).

**Constraints**: offline, deterministic, byte-identical reruns, Qt-free core.

**Scale/Scope**: at most 64 sources (MG-669 limit), unchanged.

## Constitution Check

- I Native toolchains: C++20/CMake only. PASS.
- II Offline deterministic core: pure functions over the score, no network, no randomness. PASS.
- III Modular engines: the report builder stays in mg_core analysis and reuses the shared detector library; no new
  n-gram code (MG-743 rule). PASS.
- IV MIDI correctness: reads scores through the existing importers only. PASS.
- V Test-first evidence: planted pass and fail cases per acceptance row (top mode clear, all_voice hit, unrelated
  clear). PASS.
- Qt-free core and `python -I` constraints: no Python added. PASS.

Re-check after design: PASS (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/1241-mg-1241-all-voice-rhythm-invariant-screen-mode/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/screen-all-voice.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/originality_screen.h   # ScreenMode, ScreenOptions, ScreenSource::score
src/analysis/originality_screen.cpp                 # mode, representation entries, outcome rule
src/cli/studio/studio_screen.cpp                    # --mode, keep reference songs
tests/core_standalone/screen_modes_check.cpp        # core.screen_all_voice (MG-675 plantings)
tests/screen_modes_core.cmake                            # registration (included from tests/CMakeLists.txt)
tests/cli/studio/screen/screen_modes.cmake          # cli.screen_all_voice
tests/fixtures/r6_screen/golden_screen.json         # regenerated: adds "mode": "top"
```

**Structure Decision**: extend the existing screen files; the new test program and CLI script are shared by the
MG-1241..1245 group, one case per feature.

## Complexity Tracking

None.
