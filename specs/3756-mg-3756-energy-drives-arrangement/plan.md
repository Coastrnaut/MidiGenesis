# Implementation Plan: ENERGY drives the arrangement, with a report-only contrast readout

**Branch**: `feat/mg-3756-3761-mgl-arrange` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new plain-word statement `ARRANGE ENERGY` sets `Document::arrangeEnergy`. With it the compiler, per ENGINE cell, rests support roles below their entry energy, thins the onsets of pitched non-drum cells below ENERGY 0.5 with the DENSITY selection rule applied to note starts (chords stay whole), and adds strong-beat octave doublings at ENERGY 0.7 and above. A new core readout `sectionContrast` measures the compiled score per neighbouring section pair; `mgl contrast` prints it. A guard test keeps CHART and metric sources from naming it.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl, src/generators); Qt-free, no I/O in core
**Testing**: CTest `core.mgl_arrange_group` subcases (planted plans in the test source) and `cli.mgl_*` cases
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: plans without `ARRANGE ENERGY` compile byte-identically; `energy_entry` never reaches an engine
**Scale/Scope**: a few source files, one test file

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (core code in src/mgl, no Qt, no I/O; same seed, same
  bytes). III modular, opt-in: PASS. IV MIDI correctness: compiled songs still pass the score validator: PASS.
  V own tests only (feature regexes, cli mgl suite): PASS. VI no quality claim; contrast and endings are described, not
  scored: PASS. VII planted fixtures only, no copied music: PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h         Document::arrangeEnergy
include/midigenesis/mgl/contrast.h    SectionContrast, sectionContrast(), contrastJson(), contrastText()
src/mgl/parser.cpp, format.cpp, ast_json.cpp, schema.cpp, grammar_export.cpp, coverage.cpp   ARRANGE ENERGY
src/mgl/compiler.cpp                  energy steps per ENGINE cell (rest, thin, double), note mgl.compile.energy_arranged
src/mgl/semantic.cpp                  PARAM energy_entry range 0..1 (track parameter)
src/mgl/contrast.cpp                  readout
src/cli/mgl_cli.cpp                   mgl contrast
tests/core_standalone/mgl_arrange_group_check.cpp, tests/mgl/CMakeLists.txt, tests/mgl/contrast_guard.cmake
```

## Design

1. Parser: `ARRANGE` is a plain-word statement (as CHANNELS); it must be followed by the keyword ENERGY. Duplicate:
   mgl.parse.duplicate_statement. JSON `"arrange": "energy"` (omitted when absent). Format writes `ARRANGE ENERGY` after
   CHANNELS.
2. Compiler, ENGINE cells only, when `doc.arrangeEnergy` and the section has ENERGY e (start energy):
   entry = PARAM energy_entry if set, else 0.4 for pad/strings/arpeggio/winds/brass/percussion, else none. e < entry: the
   cell plays no note. Else, non-drum non-percussion and e < 0.5: thin onsets to the share 0.4 + 1.2 e (DENSITY selection rule over distinct starts). Else pitched,
   not bass, e >= 0.7: strong-beat octave copies within the register top. Steps run after DENSITY/VARIATION/TENSION and
   before the section velocity factor. `energy_entry` is erased from the engine params like density_mode.
3. Readout: compile result -> per section (by composition section bars) per track: onsets, onsets per beat, mean
   velocity, min and max pitch, plays. Pairs i, i+1. Flag rule as FR-007.
4. CLI `mgl contrast PLAN [--seed N] [--json]`: compile like `mgl compile` (no files), print text or JSON.
5. Guard: a CMake script lists src/mgl/chart*.cpp, src/analysis/*.cpp and src/mgl/*metric*.cpp and fails if any names
   `contrast.h` or `sectionContrast`.

## Evidence

- `mgl.arrange.energy_rest_thin_double` (AC-1, SC-001): planted 0.2/0.8 plan; onsets, playing tracks and span.
- `mgl.arrange.energy_off_unchanged` (FR-002): the same plan without the switch keeps equal onsets in both sections.
- `mgl.arrange.contrast_pairs` (AC-2, SC-002): three sections give two pairs; flag set without the switch, clear with it.
- `cli.mgl_contrast_text`, `cli.mgl_contrast_json` (FR-008).
- `mgl.arrange.contrast_guard` (AC-3, SC-004): CMake script over the CHART and metric sources.
- Byte-identity of every other plan: the existing compile and corpus pin tests (`cli.mgl_compile_*`, `mgl.corpus*`).

## Complexity Tracking

None.
