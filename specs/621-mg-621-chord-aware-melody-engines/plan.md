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
src/mgl/compiler.cpp                           density_mode sustain; mgl.compile.density_strong_beats note
src/mgl/examples.cpp (rules text)              unchanged (reference SHA-256 pinned by tests and MCP interop fixtures)
src/mcp/generator_tools.cpp                    refuse fractional integer params (registry.param_integer)
tests/core_standalone/chord_aware_engines_check.cpp, tests/CMakeLists.txt
docs/catalog/strategies.md (+ fixtures/integration reports if regenerated)
```

**Structure Decision**: all behaviour in mg_core; the only shared files with other Round 5 features are the MGL
parameter validators (semantic.cpp, arrangement.cpp), and the compiler cell loop.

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

## Amendment 2026-12-03: sentence redesign under chord_snap (US6, FR-014..FR-018, SC-006)

Owner direction: "i think we should redesign as required to make it work". Research proposal:
docs/lab/mg621-sentence/README.md (variant C-sec, hybrid shifts; read-only research evidence).

**Scope**: engine-local, Qt-free. Files: `include/midigenesis/generators/phrase_architecture.h` (a `SentenceTheme`
holder and an optional `theme` argument on `realize`), `src/generators/phrase_architecture.cpp` (theme reuse, fragment
continuation, hybrid statement shift, anti-loop), `tests/core_standalone/chord_aware_engines_check.cpp` (floors, timing
check exemption, design check), new evidence scripts and logs under `.autonomy/evidence/MG-621/`, spec documents. No
MGL, compiler, StrategyInput, catalogue or fixture-format change.

**Constitution re-check**: II (deterministic, offline core) pass - no random draws added or removed, every sentence
still draws its three materials; III (modular engines) pass - opt-in path only; V (test-first) pass - red-phase log of
the new design check before the engine change; VI (honest claims) pass - symbolic guards only, nobody listened.

**Design**:
1. `realize(plan, in, startBar, rng, frozen, theme)`: when `chord_snap = 1` and the plan has a continuation unit
   (sentence, compound period), the "sentence design" path is used. A null `theme` means a local theme for this plan.
2. Theme: if the theme is empty, run the existing D8 per-material fit and store the first basic-idea statement (m0 with
   its shift and per-note changes) as a cell of (relative onset, duration, pitch). Later sentences skip the fit.
3. Statement placement (`placeStatement`): cell notes placed at the unit start and cut at the body end; candidates exact
   t in -12..12 (all pitches in the scale unless t = 0) and scale-step k in -3..3 (base scale pitch plus chromatic
   offset), every pitch in [low, high]; score = strong-beat chord tones among notes inside the engine call's span;
   best exact vs best scale-step, exact on ties; inside a mode smallest |shift|, then downwards. A candidate equal to
   the `avoid` pitches (previous fragment) is skipped; if none remains the unshifted cell is used.
4. Units: basic idea / repetition -> full cell (first note accented at a phrase start); continuation -> F1 and F2 (the
   cell's first half, durations cut at the half), F2 avoiding F1; cadential -> F3 over the first half unit of the body
   (avoiding F2), `approach()` for any rest of the body, then the unchanged cadence note.
5. The strategy passes one `SentenceTheme` per engine call; the free-note snap and the frozen flags work as before.

**Verification**: measure_snap.py (unchanged script, new output file) for all five engines and the unit_bars 4 row; a new
`measure_sentence_guards.py` (per-song and per-run minima, relative guard, max consecutive bar copies, unit_bars 1..4,
phrase_compound_period, snap-off byte identity against the pre-change binary); `core.chord_aware_engines` with new
floors, the timing exemption and a design check; regressions over generators, catalog, mgl, corpus, melody and mcp.

## Amendment 2026-12-03, second: snap on for authored leads (US7, FR-019..FR-024, SC-007)

Owner decision (answer to "Turn chord_snap on for AI- and template-written leads, keeping the engine default off?"):
"Yes, do item 1". Branch `feat/mg-621-snap-for-authored-leads` on top of the sentence redesign.

**Technical context**: C++20, MSVC, CMake; all changes in the Qt-free core (`mg_core`: mgl, generators, ai, composer,
orchestration). No new dependency, no Qt, no network, no grammar change.

**Scope / files**:
- New `include/midigenesis/mgl/authored_leads.h` + `src/mgl/authored_leads.cpp`: `snapAuthoredLeads(Document&)`
  (FR-019/020/022/024), returning the additions; `engineTakesChordSnap(id)` asks the generator registry whether the
  engine declares `chord_snap`.
- `src/composer/ai_song_flow.cpp` `generationPlanText`: apply before formatting (AI song flow: model and offline plans).
- `src/orchestration/lead_composer.cpp` `planComposition`: apply before validation (offline planner; today its lead is
  a THEME, so a no-op that keeps any future engine lead covered).
- `include/midigenesis/generators/song.h` / `src/generators/song.cpp`: `ComposeRequest::roleParams` (per-role engine
  parameter values, applied only when the role's engine declares the parameter, after the energy/density defaults).
- `src/ai/ai.cpp` `requestFromPlan`: `roleParams[Lead]["chord_snap"] = 1` (one-step AI plan and its algorithmic
  fallback).
- Test: new `tests/core_standalone/authored_leads_check.cpp` registered as `core.authored_leads` (Release and the
  Qt-free core suite).

**Constitution check**: I (Qt-free core) pass; II (offline, deterministic) pass - pure plan rewrite, no draws; III
(modular engines, opt-in) pass - engine default unchanged; V (test-first) pass - red-phase log before code; VI (honest
claims) pass - no listening claim, the owner decision rests on symbolic guards. Re-checked after design: pass.

**Not changed (decided)**: songwriter guide / MGL model reference text (the product adds the parameter; MG-628 hashes
stay pinned); MCP tools and CLI `compile` (person or external agent authored text); specialist engine swaps through
transactions (no parameter field; follow-up); genre songs composed without an AI plan (stay byte-identical).
