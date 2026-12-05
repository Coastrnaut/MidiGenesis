# Research: MG-736 single key-estimate module

## R1. Where the current estimator lives and what it does

- Decision: wrap, do not rewrite. `estimateKey` (src/analysis/analysis.cpp) builds a duration-weighted pitch-class
  histogram over pitched tracks with bass-role tracks x2.0, multiplies the last chord-map root's pitch class by 1.25 in
  `NotesAndFinalChord`, and picks the first strictly greater Pearson r over 24 KK rotations (k ascending, major before
  minor, start -2.0). Its file-local `pearson` returns 0 when either variance is 0 or n < 2.
- Rationale: bit-for-bit equivalence needs the same operation order; moving the loop verbatim into the module and
  making `estimateKey` call it is the smallest change.
- Alternatives: keep `estimateKey` and add a parallel `estimateKeyWith` (rejected: a second estimator, the failure the
  spec forbids); change `KeyEstimate` (rejected: aggregate users and the unit test rely on it).

## R2. Callers on main

- analysis.cpp metric path (`estimateKey(c, KeyEvidence::NotesOnly)`, line ~568), structure_adherence.cpp:180
  (`NotesOnly`), tests/unit/test_analysis.cpp (both variants). No other estimator or KK table in src/ or include/
  (searched for the profile literals and "Krumhansl"). Decision: callers unchanged (clarification Q1, D4).

## R3. Profile values and sources

- Decision: take section 12.1 of the frozen theory definitions verbatim: `kk` (agreed by music21, Essentia,
  partitura; KK 1982 table not read), `temperley` (Temperley 1999 values per Essentia and partitura; not the
  Kostka-Payne 2007 profile that music21/justkeydding name "temperley"), `as` (justkeydding `albrecht_shanahan1`,
  GAP: unverified). The shipped `kk` table in analysis.cpp equals section 12.1 exactly.
- Rationale: the frozen definitions are the agreed source for MG-725/728/736; they forbid presenting `as` as
  published until verified.
- Alternatives: read the 2013 paper (not available offline to an agent; research may verify later and a new MG id
  changes the status); drop `as` (rejected: in scope and needed for the profile comparison).

## R4. Matching for `as`

- Decision: Euclidean distance on sum-normalised vectors by default for `as` (frozen definitions D6), Pearson for
  `kk`/`temperley`; explicit override allowed and recorded in `match`.

## R5. Ties and undefined input

- Decision: tied keys per D7 (1e-9 absolute, lowest tonic, major first), but the reported key keeps today's
  first-strictly-better rule (Assumption A2). Undefined input is flagged (`defined=false`, reason) without changing the
  key/score the shipped path returns.
- Alternatives: report key null (rejected: breaks bit-for-bit equivalence of the `KeyEstimate` struct).

## R6. Golden record and equality

- Decision: capture `tonic`, `mode` and the score's IEEE-754 bit pattern (hex) per composition and evidence variant
  into tests/r6/theory/key/shipped_golden.txt with the equivalence program's `capture` mode, run on the unchanged code
  before analysis.cpp is edited; commit it in its own commit so the history shows it predates the module.
- Rationale: exact equality, readable diffs, independent of printf rounding.

## R7. Chord-map variants for the invariance test

- Decision: per composition, variants: chord map removed; last chord root set to each of the 12 pitch classes (11
  changes); chord map replaced by a fixed I-IV-V-I in C spanning the same length; compare `toJson(result).dump()`
  strings. Compositions without a chord map get one added (all variants).

## R8. Single-estimator scan

- Decision: `core.r6_key_modes` scans src/ and include/ (repo root passed as argument) for the three profiles' first
  four values as written (`6.35, 2.23, 3.48, 2.33`, `6.33, 2.68, 3.52, 5.38`, `5.0, 2.0, 3.5, 2.0`, `5.0, 2.0, 3.5, 4.5`,
  `0.238, 0.006, 0.111`, `0.220, 0.006, 0.104`); each must occur only in src/analysis/key_estimate.cpp. A planted copy
  in a temporary directory proves the scan detects it (negative self-test).
