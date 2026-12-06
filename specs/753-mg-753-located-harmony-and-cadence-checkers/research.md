# Research: Located harmony and cadence checkers (MG-753)

Sources read: the frozen theory definitions (MG-725) sections 2, 11, 13-15; MG-728 contracts/reference-cli.md at
695fa545; MG-736 contracts/key-estimate-api.md at 42db65f1; include/midigenesis/theory/theory.h and
src/theory/harmony.cpp (`classifyCadence`); include/midigenesis/core/score.h; the MG-725 dev fixtures (notes.json and
label.json of the cadence passages). Not read (independence rule B5): scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move) and the
reading-decisions and adjudication sections of MG-728's protocol and spec (see the disclosure in spec.md).

## R1 Subtype source: frozen table vs `classifyCadence`

- Decision: the frozen section 11 table decides the subtype; `classifyCadence` is reused for the evidence field
  `family`.
- Rationale: `classifyCadence` has no PAC/IAC split and differs from the frozen table on a final V7 (half vs `none`
  `v7_final`), a final inverted V (half vs `none` `inverted_v_final`), V7 -> V (none vs HC) and minor v -> i (authentic
  vs unknown span). Findings must match the frozen labels; keeping the family makes the difference visible to readers.
- Alternatives: change `classifyCadence` (rejected: FR-015, existing callers in MGL and MCP); ignore it (rejected: the
  plan entry asks for reuse).

## R2 Labeller rule

- Decision: duration-weighted pitch-class template match over nine qualities, eligibility root + third (+ seventh),
  coverage, floor 2/3, ties by key vocabulary then bass, else `unlabelled`.
- Rationale: the plan entry fixes template match with bass tie-break and "never guessed"; eligibility stops a bare
  dyad or fifth from being named; the floor stops clusters being named; the vocabulary step names inverted symmetric
  chords (viio7) the way the chord map does.
- Alternatives: profile correlation (rejected: no source fixes a chord profile); root-finding by lowest note only
  (rejected: fails the cadential six-four convention and inversions).

## R3 Realised spans

- Decision: final [tf, min(next phrase end, section end, tf + 1 bar, last note end)); penultimate from the onset of the
  bass note sounding at tf - 1, capped at one bar and at the previous phrase end; two beats when the bass rests.
- Rationale: on every dev cadence passage the bass changes with the chord, so these bounds equal the chord-map spans
  at the phrase end (penultimate except where the chord map merges a repeated chord, which labels the same).
- Alternatives: fixed one-beat windows (rejected: misses half-note harmony); harmonic segmentation of the whole song
  (rejected: out of scope, a new algorithm without a source).

## R4 Key for the realised mode

- Decision: MG-736 `notes_only` with default options, passed in as a `KeyEstimateResult`; a supplied key is the only
  alternative and is labelled `supplied`.
- Rationale: clarification Q1; tests isolate the labeller and classifier with the construction key and check the
  `notes_only` wiring separately (spec US1 scenario 7).

## R5 Oracle use

- Decision: the MG-728 `check` CLI only, as a subprocess on the dev passages, results saved as evidence and compared
  by the checker test's optional `--compare-reference` mode; agreement count only.
- Rationale: independence rule B5; the reference validates its input strictly (exit 5 for a phrase end that is not a
  chord-span onset, among others) and exit 1 is a reference bug, so non-zero exits are "oracle not applicable".

## R6 Voice order for product songs

- Decision: declared order when given, else mean pitch descending.
- Rationale: frozen convention says role order comes from the passage; product songs carry none, so a documented,
  recorded default is needed (reversible, plan A3).
