# Implementation Plan: Chord-aware melody engines

**Branch**: `621-mg-621-chord-aware-melody-engines` (slot branch `feat/mg-621-chord-aware-engines`) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/621-mg-621-chord-aware-melody-engines/spec.md`

## Summary

Five lead engines ignore the chords; one search engine fails in 3/4; DENSITY leaves holes and can silently empty strong
beats; fractional integer parameters are truncated; contour leads leap. The plan adds opt-in engine parameters
(`chord_snap` on the motif and phrase families, `span` on the contour family), one track parameter (`density_mode`)
consumed by the MGL compiler, an `integer` flag on parameter declarations enforced at plan validation and in the MCP
run path, a compile warning for emptied strong beats, and a narrowly scoped fix for the 3/4 cadence case. Every default
output stays byte-identical (catalogue fixtures and fixture hashes).

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 for the measurement script

**Primary Dependencies**: mg_core only (generators, mgl, analysis); no Qt in the changed core code

**Storage**: N/A (no new persisted data)

**Testing**: Qt-free core check program `core.chord_aware_engines` (mg_core_tests runner; runs in the Release and the
core-only presets), existing `catalog.*`, `core.mgl_standalone`, `test_catalog`, `test_melody_search`, `test_mgl_*`,
`test_mcp_generators`, `cli.mgl_examples_drift`, `docs.*`; a Python measurement script over the lab songs

**Target Platform**: Windows x64 native

**Project Type**: desktop app with a Qt-free core library and CLI

**Performance Goals**: snap and sustain linear in notes; no measurable compile-time change

**Constraints**: default outputs unchanged; core Qt/network-free; MGL edits limited to parameter plumbing

**Scale/Scope**: 29 engines gain `chord_snap`, 6 gain `span`, ~25 parameters get the integer flag

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake only |
| II Local-first, offline, deterministic core | Pass: core-only change; deterministic; no network, no provider |
| III Modular engines | Pass: opt-in parameters through the registry contract; engines unchanged by default |
| IV Verified MIDI correctness | Pass: snap keeps timing; sustain never overlaps or crosses the section end; tests check both |
| V Test-first evidence | Pass: red-phase log in .autonomy/evidence/MG-621/ before implementation |
| VI Honest quality claims | Pass: chord-tone and recurrence numbers are symbolic guards, not listening results |
| VII Provenance and license | Pass: original implementation; method cited from the research report and catalogue provenance |
| Studio 2.0 durable control | Pass: no workspace or locking change; compile output only |

No violations; complexity tracking not needed.

## Project Structure

### Documentation (this feature)

```text
specs/621-mg-621-chord-aware-melody-engines/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/engine-parameters.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/math.h          ParamSpec.integer, chordSnapParam(), snapStrongBeatsToChordTones(), checkParamValue()
include/midigenesis/generators/generators.h    PhraseSpec.spanDegrees
src/generators/melody.cpp                      snap helper; contour span window
src/generators/math_engines.cpp                checkParamValue(); registry add() integer-bounds check
src/generators/catalog.cpp                     chord_snap on motif_* and phrase pairs; span on contour_*; integer flags
src/generators/motif_transforms.cpp            chord_snap on the 12 motif transform engines; integer flag
src/generators/phrase_architecture.cpp         chord_snap on the 8 phrase_* engines; integer flag
src/generators/melody_search.cpp               3/4 trailing-phrase fold; integer flags
src/generators/{harmonic_progressions,melodic_expectation,tonal_motion,voice_leading}.cpp, src/evolution/lab.cpp  integer flags
src/generators/catalog_integration.cpp         integer parameter bounds gap
src/mgl/semantic.cpp, src/mgl/arrangement.cpp  mgl.sem.param_integer; density_mode accepted; density_mode_unused warning
src/mgl/compiler.cpp                           density_mode sustain; mgl.compile.density_strong_beats warning
src/mgl/examples.cpp (rules text)              one sentence on chord_snap/density_mode/span (regenerates model-reference.md)
src/mcp/generator_tools.cpp                    refuse fractional integer params (registry.param_integer)
tests/core_standalone/chord_aware_engines_check.cpp, tests/CMakeLists.txt
docs/catalog/strategies.md (+ fixtures/integration reports if regenerated), docs/mgl/model-reference.md
```

**Structure Decision**: all behaviour in mg_core; the only shared files with other Round 5 features are the MGL
parameter validators (semantic.cpp, arrangement.cpp), the compiler cell loop and the examples rules text.

## Design

1. **Integer flag**: `ParamSpec` gains a trailing `bool integer = false` (aggregate initialisers stay valid).
   `GeneratorRegistry::add` refuses an integer parameter with non-integral min/max/default. `checkParamValue(spec, v)`
   returns `registry.param_range` or `registry.param_integer` errors; MGL and MCP call it. `registry.run` keeps its
   current checks (internal samplers truncate as documented).
2. **Snap**: `snapStrongBeatsToChordTones(notes, ctx, low, high)` - for each note whose onset is a strong beat of its
   bar (beat 0; beat 2 when numerator 4; beat 3 when numerator 6), if its pitch class is not in the chord at the
   onset, replace the pitch by the nearest pitch in [low, high] with a chord pitch class (ties: nearer the previous
   output note, then lower). Engines add `chordSnapParam()` and call the helper when `chord_snap >= 1`, after their
   own generation, so the random stream is consumed identically.
3. **3/4 fold**: in `cadenceTargeted`, compute the phrase index of each bar with a fold: if the final phrase would be
   one bar whose last strong beat is beat 0 and the previous phrase would end on a half cadence (even index), that bar
   belongs to the previous phrase (which becomes the last, authentic phrase). Cases that are feasible today are never
   folded.
4. **density_mode**: a reserved track parameter (`kDensityModeParam`, 0..1 integer). Semantic and arrangement accept it
   on any engine track/IN block; the compiler erases it from the engine parameters, then thins; mode 1 extends each
   kept note group to the next kept onset, but not past the last end of the notes dropped before it or the section end.
5. **Strong-beat warning**: in the compiler, for non-percussion cells with DENSITY in (0,1): count strong-beat onsets
   before and after thinning; warn when before > 0 and after == 0.
6. **Contour span**: `PhraseSpec.spanDegrees` (0 = whole register); `generatePhrase` restricts the candidate list to a
   centred window of span+1 scale pitches before the contour mapping; the existing strong-beat snap still searches only
   that window, keeping steps small.

## Complexity Tracking

None.
