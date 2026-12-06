# Implementation Plan: Located harmony and cadence checkers

**Branch**: `feat/mg-753-cadence` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/753-mg-753-located-harmony-and-cadence-checkers/spec.md`

## Summary

A Qt-free cadence checker in the mg_core theory module, with its own header, that classifies the cadence at every
phrase end by the frozen definitions section 11 (PAC, IAC, HC, PC, DC, none) and reports located `mg.theory.finding/1`
objects in two separately reported modes: `realised_notes` (a new notes-to-chord labeller names the penultimate and
final realised spans as romans in the MG-736 `notes_only` key; bass and top read from the notes) and `chord_map` (the
declared chord map and declared key). The existing `theory::classifyCadence` is reused for the cadence family recorded
in the evidence; the frozen table decides the subtype. Pure functions over a `Composition`, options and a key result;
three core tests (Release and core-release) prove the classification on the MG-725 development split, the chord-map
independence of the realised mode, and the labeller on unambiguous and planted ambiguous spans.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), CMake presets.

**Primary Dependencies**: mg_core only: `midigenesis/theory/theory.h` (`classifyCadence`, `cadenceName`, `pc`),
`midigenesis/core/score.h` (`Composition`, `ChordEvent`, `Section`, `KeySignature`), `midigenesis/core/json.h`
(canonical report JSON), and MG-736's `midigenesis/analysis/key_estimate.h` (`KeyEstimateResult`, `KeyMode`,
`estimateKeyWith`, `toJson`) per contracts/key-estimate-api.md at 42db65f1. Tests also use `midigenesis/mgl/*` (compile
the R6-004 songs) and the test harness `mg_test_main.h`.

**Storage**: N/A (pure functions; tests read committed fixtures).

**Testing**: three Qt-free CTest programs registered in tests/core/CMakeLists.txt beside `core.r6_theory_fixtures_load`
(they run in the Release and the core-only presets).

**Target Platform**: Windows x64 (windows-msvc-release, windows-msvc-core-release).

**Project Type**: library module (mg_core theory) plus tests.

**Performance Goals**: a song of 24 R6-004 size (about 40 bars, 6 tracks) checked in both modes in under 50 ms in
Release (measured in the checker test and logged; informational, not a gate).

**Constraints**: Qt-free, no I/O, no clock, no randomness, no network; deterministic canonical JSON; frozen definitions
and MG-725 fixtures never edited; no existing metric, golden or fixture hash changes; independence rule B5.

**Scale/Scope**: 31 dev cadence passages (12 positives, 12 hard negatives, 7 worked examples), 62 unambiguous spans,
at least 6 planted ambiguous spans, 24 R6-004 songs.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake presets only; new source is picked up by the theory module glob | pass |
| II Offline deterministic core | Pure functions in mg_core, no Qt, no I/O, byte-identical reports (FR-012, FR-013) | pass |
| III Modular engines | New header in theory; depends on analysis key_estimate.h only through types and one call in the convenience entry; no generator or engine change | pass |
| IV MIDI correctness | No MIDI import/export change | n/a |
| V Test-first, evidence | The three named tests are written first and fail before the checker exists; evidence under .autonomy/evidence/MG-753/ | pass |
| VI Honest quality | Findings are definition checks, not quality judgements; reference comparison reported as agreement, never accuracy | pass |
| VII Provenance, privacy | No third-party code, no data beyond committed fixtures; no credentials or user paths in output | pass |

Post-design re-check (after Phase 1): unchanged, all pass.

## Design

### API (contracts/cadence-checker-api.md)

Header `include/midigenesis/theory/checkers_harmony.h`, namespace `mg::theory`:

- `labelSpan(const Composition&, Tick start, Tick end, const KeySignature& key, const SpanLabelOptions&)` ->
  `SpanLabel` (FR-007).
- `checkCadencesChordMap(const Composition&, const CadenceOptions&)` -> `CadenceModeReport` (FR-004).
- `checkCadencesRealised(const Composition&, const analysis::KeyEstimateResult& notesOnlyKey, const CadenceOptions&)`
  -> `Result<CadenceModeReport>`; refuses a key result whose mode is not `notes_only`
  (`cadence.key_not_notes_only`) (FR-005).
- `checkCadencesRealisedWithKey(const Composition&, const KeySignature& supplied, const CadenceOptions&)` ->
  `CadenceModeReport` (key source `supplied`).
- `checkCadences(const Composition&, const CadenceOptions&)` -> `Result<CadenceResult>`: runs
  `analysis::estimateKeyWith(c, {.mode = KeyMode::NotesOnly})` and both modes; the only function that calls the key
  module.
- `toJson(const CadenceModeReport&)`, `toJson(const CadenceResult&)`: canonical, sorted keys.

The realised functions take the composition by const reference and read only `tracks` (notes, channel, name),
`sections`, `timeMap` and the options; a test-only probe is not needed because US2 proves it by perturbation.

### Phrase ends (FR-010)

`CadenceOptions::phraseEnds` (optional list of ticks) wins; otherwise each section end E = (startBar + bars) bars in
the time map gives a phrase end per mode: chord-map mode = onset of the merged chord span sounding at E - 1; realised
mode = onset of the harmonic span containing E - 1 (FR-006). Not found -> location-level `unknown_phrase_end` at E.
A declared empty list -> rule-level `no_phrase_end` (no section fallback). Section-derived entries are keyed by section
end; a later section end with the same tick -> `unknown_phrase_end` detail `shared_phrase_end` (red-team m6).

### Voices (FR-011)

`CadenceOptions::voiceOrder` (track indexes, highest first) when declared; the fixture loader declares track order.
Otherwise non-percussion tracks (channel != 9, at least one note) sorted by mean pitch descending, ties by index;
`voice_order` recorded. Voice names are track names. Finding `tracks` = positions in the voice order used (frozen
§15); `composition_tracks` added when the order is not declared (red-team M2 g).

### Chord-map mode (FR-004, FR-003)

Merge consecutive spans with equal roman and equal pitch classes (frozen section 2). Roman outside the frozen
vocabulary of the declared key's mode, or a gap -> `unknown_chord`. Penultimate = merged span ending at tf; final =
merged span starting at tf. Bass = lowest voice's pitch at the span onset (none if it rests); top per section 11. Key =
declared key in effect at tf (last `keyChanges` entry with bar <= bar(tf), else `key`); `keyDeclared == false` ->
`no_key`. Chord root and pitch classes come from the chord map's `root` and `pitchClasses`.

### Realised mode (FR-005, FR-006, FR-009)

Harmonic segmentation per FR-006 (red-team B1): beat windows from the time map (480 ticks in the fixtures), extra cuts
at phrase ends and section boundaries, each window labelled by labelSpan, consecutive windows with the same label
merged into harmonic spans; bass-note onsets never cut. Final span = harmonic span starting at tf; penultimate =
harmonic span ending at tf (not earlier than the previous phrase end). Labeller per FR-007 over all
non-percussion voices. Bass = lowest voice's pitch at the span onset; top as in section 11 (highest voice). Root and
pitch classes from the labelled chord. `unlabelled` -> `unlabelled_span` (labeller reason in the entry), `unknown` ->
`unknown_chord`, phrase end at 0 -> `no_penultimate`. Undefined key -> `no_key`; a `notes_only` key tied for first place -> `no_key` detail `tied` (red-team m5). Scope:
`declared_voices`, `monophonic_tracks`, `diagnostic_polyphonic` or `diagnostic_unquantised` (any onset or end off the
PPQ/4 and PPQ/6 grids; precedence over polyphonic), `scope_flags` and `off_grid_notes` (FR-018, red-team M6).

### Labeller (FR-007)

Candidates: 12 roots x {maj [0,4,7], min [0,3,7], dim [0,3,6], aug [0,4,8], dom7 [0,4,7,10], maj7 [0,4,7,11],
min7 [0,3,7,10], hdim7 [0,3,6,10], dim7 [0,3,6,9]}. Weights: integer ticks per pitch class (clipped to the span),
fixed order 0..11. Eligibility: root and third weight > 0 (seventh chords also the seventh). Seventh-superset rule
(FR-007, red-team M3): a seventh chord containing an eligible triad is eligible only when its added pitch class sounds
for more than half the span or sounds at the span onset for at least one beat. Coverage = in-template
weight / total. Reason order: `empty`, `no_template`, `low_coverage` (best < floor, default 2/3), `tie`. Ties within
1e-9: vocabulary step, then bass step (FR-007). Naming table (key mode -> (root offset, quality) -> roman):
major: (0,maj) I, (2,min) ii, (2,min7) ii7, (4,min) iii, (5,maj) IV, (7,maj) V, (7,dom7) V7, (9,min) vi, (11,dim) viio,
(11,dim7) viio7, (11,hdim7) viih7; minor: (0,min) i, (2,dim) iio, (2,hdim7) iih7, (3,maj) III, (5,min) iv, (7,maj) V,
(7,dom7) V7, (8,maj) VI, (11,dim) viio, (11,dim7) viio7. Any other pair -> `unknown`.

### Classification (FR-003)

One function over (key, penultimate {roman, root, pcs, bass}, final {roman, root, pcs, bass}, top) implementing the
section 11 table in its row order, shared by both modes, plus `family = cadenceName(classifyCadence(pen, fin))` in the
evidence. Known differences of the family from the frozen subtype are listed in the contract (final V7, final
inverted V, V7 -> V, minor v -> i); the subtype always follows the frozen table.

### Scope and limitations (research rulings M5 and M10, binding)

- M10 (spec FR-018): each report gets `scope` = `declared_voices` (voice order declared), `monophonic_tracks` or
  `diagnostic_polyphonic` (any non-percussion track with two overlapping notes; the polyphonic track indexes are listed
  in `polyphonic_tracks`). A polyphonic track's bass/top reading is its lowest/highest sounding pitch. Tests and
  evidence report every count per texture (chorale, pop, worked example, product song), never pooled.
- M5 (spec FR-019): every realised report carries `limitations: ["appoggiatura_at_tc"]`; the reader contract lists
  the false-positive class until MG-874 lands.

### Files

- New: include/midigenesis/theory/checkers_harmony.h, src/theory/checkers_harmony.cpp.
- New tests: tests/r6/theory/cadence/cadence_support.h (notes.json -> Composition loader with chord map, key, phrase
  ends and declared voice order; written from the MG-725 notes format, not from any reference file),
  tests/r6/theory/cadence/cadence_checker_check.cpp, cadence_modes_check.cpp, chord_labeller_check.cpp,
  tests/r6/theory/cadence/ambiguous-spans.json (planted ambiguous and out-of-vocabulary spans with expected answers,
  plus the passing-tone controls I + passing A, IV + passing D, V + passing F),
  tests/r6/theory/cadence/classifier-table.json (FR-021: one constructed passage per §11 row and reason, with the
  expected finding), tests/r6/theory/cadence/realised-spans.json (FR-024: driving eighth bass, held-bass cadential
  six-four, the same with onsets shifted +-5/+-15/+-30 ticks, humanised next-section attack; expected spans and
  findings).
- Edited: tests/core/CMakeLists.txt (three `mg_test_program` + `add_test` blocks: `core.r6_theory_cadence_checker`,
  `core.r6_theory_cadence_modes`, `core.r6_theory_chord_labeller`, pass regex `<program>: OK`).
- New contract for readers: docs/lab/engineering/rounds/round6/contracts/cadence-checker.md (copied from
  contracts/cadence-checker-api.md at implement, with the classifyCadence difference list).
- No edit to src/CMakeLists.txt (module glob), the frozen definitions, MG-725 fixtures or any existing source.

## Test approach

- Test-first: the three programs and ambiguous-spans.json are written and registered first; they fail (do not link)
  before checkers_harmony.cpp exists.
- `core.r6_theory_cadence_checker` (US1): for the 31 dev cadence passages, chord-map findings == label `expected`
  (frozen matching: rule id, subtype, voices, tick, iac_reason, none_reason) and no other cad.type finding; realised
  findings with the construction key supplied == `expected`; realised with the `notes_only` key: key source and key
  equal `estimateKeyWith(c, {.mode = NotesOnly})`, findings == `expected` on every passage whose key matches, the
  mismatched passages printed (id, both keys) and counted; no-chord-map copy -> `no_chord_map`; an unknown span ->
  `unknown_chord`; an empty-notes copy (key module `defined` false) -> realised `no_key`, a copy
  with `keyDeclared` false -> chord-map `no_key` (spec US1 scenario 9); the 24 R6-004 songs: one finding or location-level entry per section end in each mode, two runs
  byte-identical, timing logged.
- `core.r6_theory_cadence_modes` (US2): per passage and per R6-004 song, three chord-map perturbations (romans rotated
  to another vocabulary chord, every span shifted by one beat, map removed): realised report bytes unchanged; chord-map
  report changed at every perturbed phrase end (sensitivity). An inner-voice perturbation (spec US2 scenario 3: the
  third of the final chord replaced in every inner voice that holds it): realised finding at that phrase end changes,
  chord-map report byte-identical (it reads only the chord map, declared key, bass and top). A declared-key
  perturbation leaves the realised report byte-identical. Both reports present with their mode names.
- `core.r6_theory_chord_labeller` (US3): the 62 unambiguous dev spans (penultimate and final at each phrase end, merged
  chord-map spans) labelled with the construction key == the planted roman (100%); each ambiguous-spans.json entry ==
  its expected answer and reason; cadential six-four -> I; appoggiatura span -> planted chord; an applied dominant ->
  `unknown`.
- Oracle (independence rule B5, spec FR-017): nobody working on MG-753 opens scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move) or the
  reading-decisions or adjudication sections of MG-728's protocol and spec. The reference is used only as an external
  subprocess through `python -I scripts/experiments/theory_reference/theory_reference.py check NOTES.json` (contract at 695fa545):
  an evidence task runs it on the 31 dev passages, saves the JSON outputs under .autonomy/evidence/MG-753/reference/,
  and `cadence_checker_check --compare-reference <dir>` prints the chord-map agreement count (inter-implementation
  agreement, never accuracy; a reference exit other than 0 counts as oracle not applicable). This comparison is not a
  pass condition of the named tests.
- Release build and the three tests plus the full Release suite in the slot. The core-release build and the core-only
  tests run in the lead's batch gate, not in the slot (CLAUDE.md rule B6; this overrides the preamble P5 core-release
  step for agents); the Qt-free rule is guarded meanwhile by the configure-time mg_core link check and
  `governance.qt_free_core`.

## Evidence

.autonomy/evidence/MG-753/: count-check log, release ctest logs for the three tests (the core-release log comes from
  the lead's gate) (command, exit
code, log sha256, revision), the full Release ctest log, the notes_only key mismatch list, the reference agreement
summary and the checklist count.

## Assumptions

- A1 (reversible lead decision): coverage floor 2/3 for the labeller (`low_coverage` below it); a parameter in
  `SpanLabelOptions`, recorded in every realised report.
- A2 (reversible lead decision 2026-12-05, red-team B1): realised spans cut at harmonic change over beat windows
  (FR-006); the earlier bass-onset bounds with a one-bar cap are withdrawn.
- A10 (reversible, red-team M3): seventh-superset rule with the more-than-half duration and one-beat onset thresholds.
- A11 (reversible, red-team M6): grid for `diagnostic_unquantised` = multiples of PPQ/4 or PPQ/6.
- A3 (reversible): undeclared voice order = mean pitch, highest first (product songs carry no voice identity).
- A4 (reversible): labeller candidate set of nine qualities; augmented and major seventh are candidates so that they can
  win and be reported `unknown` instead of being forced into a vocabulary chord.
- A5 (reversible): tie-break order vocabulary, then bass (inverted viio7 is named viio7).
- A6: the realised mode uses one `notes_only` key per song (MG-736 estimates per composition); per-section keys are
  out of scope and noted in the report (`key_scope: song`).
- A7: MG-736's API is as in its contract at 42db65f1; MG-728's `check` CLI as in its contract at 695fa545. Both are
  re-read after they are reported done, before implement.
- A8: The planned dependency list (MG-742) is replaced by MG-725 in the amendment window (divergence note in spec).
- A9: Red-team findings on this spec get written dispositions in redteam-dispositions.md before merge (owner rule
  2026-12-05).

## Known issues

- Implement gate (T001, 2026-12-05): the group branch feat/mg-736-874-theory-impl was cut from main 2093d3b2 (MG-728
  and MG-736 merged there) and merged this spec branch at 1c510eefe. MG-728 contracts/reference-cli.md and MG-736
  contracts/key-estimate-api.md were re-read: the only difference is the reference path
  (`scripts/experiments/theory_reference/`, wording only, fixed in spec and plan); no FR/SC change.
- Implement decisions (reversible, spec reading decisions R28-R30): realised bass/top onset tolerance PPQ/16, chord-map
  romans named from root and pitch classes when the map declares none, percussion by channel 10 or Drums/Percussion
  role.
- Finding (implement): every one of the 24 R6-004 songs is `diagnostic_unquantised` (engine note ends or onsets off
  the PPQ/4 and PPQ/6 grids; `scope_flags` also list `diagnostic_polyphonic` where a track's notes overlap), so by
  FR-023 their song-level results are diagnostics for MG-756 and E17.
- The realised mode with the `notes_only` key may estimate a different key on short minor-mode passages; those
  passages are reported, not counted as passes or failures (spec US1 scenario 7). (Recorded at plan time.)
- Analyze round 1 (2026-12-05): 1 HIGH (realised `unknown_chord` untested) and 4 MEDIUM (realised edge cases, dev
  determinism, privacy scan, modes self-test) fixed in tasks.md T009, T015, T024. Round 2: 0 CRITICAL, 0 HIGH.
- LOW (open): the chord-map side of the tick-0 edge case (`unknown_chord`) has no dedicated test step; it follows from
  the same span lookup tested by T009 (e).
- LOW (open): the 50 ms per-song timing goal is informational and logged only (T024), not a gate.
- LOW (open): the realised mode's voices come from the declared order or mean pitch; product songs with crossing
  parts may name another track as the highest voice (recorded by `voice_order`; A3 reversible).

## Project Structure

### Documentation (this feature)

```text
specs/753-mg-753-located-harmony-and-cadence-checkers/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cadence-checker-api.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/theory/checkers_harmony.h
src/theory/checkers_harmony.cpp
tests/r6/theory/cadence/
├── cadence_support.h
├── cadence_checker_check.cpp
├── cadence_modes_check.cpp
├── chord_labeller_check.cpp
└── ambiguous-spans.json
tests/core/CMakeLists.txt   (three test registrations)
docs/lab/engineering/rounds/round6/contracts/cadence-checker.md
```

**Structure Decision**: single library module (mg_core theory) with its own header, so the MG-742 voice checker header
is never shared; tests beside the MG-725 fixtures under tests/r6/theory/.

## Complexity Tracking

No constitution violation to justify.
