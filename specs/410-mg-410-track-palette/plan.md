# Implementation Plan: MG-410 Track palette

**Branch**: `worktree-agent-a7a892f10ec719927` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free palette module to mg_core (`include/midigenesis/pianoroll/palette.h`, `src/pianoroll/palette.cpp`) that
parses the MG-312 design tokens (embedded at configure time from `docs/round3/design/tokens.json` as a byte array,
`build/.../generated/design_tokens_embedded.cpp`), applies the stable-ID rule, computes WCAG contrast and
Machado-simulated CIELAB separation, validates custom colours per theme, defines non-colour note cues, picks label
ink, and builds an MG-407 `RenderTheme` (track colour, pattern, outline, labels in the Label layer). The draw list
gains label support (`RenderTheme::noteLabel`, `labelInk`, `labelMinWidth`). Proof: a C++ checker with thresholds and
distinctness tests, plus an independent oracle: the checker dumps its numbers as JSON and a Python test compares them
with `scripts/design_tokens.py` (MG-312 reference) within 1e-9.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX); Python 3.10+ standard library for the oracle test.

**Primary Dependencies**: mg_core (`Json`, `Result`), MG-407 draw list, MG-409 layer model; `scripts/design_tokens.py`
as reference (test only).

**Storage**: none new; tokens embedded read-only; custom colours remain in the MG-409 document.

**Testing**: `core.pianoroll_palette` (C++ checker) and `core.pianoroll_palette_oracle` (Python vs dump), every preset
where Python is found; `test_layered_roll_raster` extended with a token-themed render (patterns, dashed outline, labels).

**Target Platform**: Windows x64, Qt 6.5+ raster painting for the GUI part.

**Project Type**: core library extension + Qt backend detail.

**Performance Goals**: palette parsed once (lazy static); styling O(1) per track.

**Constraints**: no colour literals duplicated from tokens in code (black/white label ink is a rule, not a palette);
no Qt in core.

**Scale/Scope**: 12 x 2 colours, 4 patterns, 3 themes, 5 note states (32 combinations, 24 valid).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: palette, cues and theme are mg_core; only painting is Qt. |
| V Test-first, independent oracle | Pass: red-phase log; Python reference comparison. |
| VI Honest claims | Pass: simulation is not human evaluation; label HC 7:1 not reached on coloured notes (reported). |
| VII Provenance | Pass: original MG-312 palette; sources S427, S388, S390, S391. |

Post-design re-check: pass.

## Project Structure

```text
specs/410-mg-410-track-palette/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/palette-contract.md
src/CMakeLists.txt                              # embed tokens.json bytes into mg_core (generated .cpp)
include/midigenesis/pianoroll/palette.h, src/pianoroll/palette.cpp
include/midigenesis/pianoroll/drawlist.h, src/pianoroll/drawlist.cpp   # label support
tests/core_standalone/pianoroll_palette_check.cpp (+ --dump), tests/scripts/pianoroll_palette_oracle.py
tests/pianoroll.cmake, tests/gui/test_layered_roll_raster.cpp
docs/round3/research/track-palette.md
```

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Configure-time byte embedding of tokens.json | One source of truth at run time without shipping a loose file | Copying values into code would create a second palette; loading from disk at run time needs a deployed path and a failure mode |
