# Research: MG-736 single key-estimate module

## R1. Where the current estimator lives and what it does

- Decision: wrap, do not rewrite. `estimateKey` (src/analysis/analysis.cpp) builds a duration-weighted pitch-class
  histogram over pitched tracks with Bass-role tracks x2.0, multiplies the pitch class of `chords.back().root` by 1.25
  in `NotesAndFinalChord`, and picks the first strictly greater Pearson r over 24 KK rotations (k ascending, major before
  minor, start -2.0). Its file-local `pearson` returns 0 when either variance is 0 or n < 2.
- Rationale: bit-for-bit equivalence needs the same operation order; the legacy fields reproduce it exactly.
- Alternatives: a parallel estimator (rejected: the failure the spec forbids); changing `KeyEstimate` (rejected:
  aggregate users and the unit test rely on it).

## R2. Callers on main

- `promptAdherence` (analysis.cpp ~568, `NotesOnly`, prints the estimate only), structure_adherence.cpp:180
  (`NotesOnly`, passes `section.key_estimate` when the estimate equals the requested key), tests/unit/test_analysis.cpp
  (both variants). No metric calls it; `shipped` has no product caller (red-team #9). No other estimator or KK table in
  src/ or include/.
- Consequence (red-team #3): a flat section declared C major passes `section.key_estimate` today, because the legacy
  estimate is C major. FR-019 adds a guard.

## R3. Profile values and sources

- Decision (lead B1): `kk` and `temperley` only, from section 12.1 of the frozen definitions (agreed open
  implementations; music21's and justkeydding's "temperley" is the Kostka-Payne 2007 profile, not the 1999 one). The
  shipped `kk` table equals section 12.1 exactly.
- `as` (Albrecht-Shanahan 2013) is deferred to MG-876: the red team found only open implementations agreeing with
  variant 1 (justkeydding `albrecht_shanahan1`, AMADS `AlbrechtShanahan`), the paper appendix unread, and the minor
  profile summing to 0.998; section 12.1 forbids entering the values before they are verified.

## R4. Ties, key and legacy fields

- Decision (lead M2): `key` per D7 (lowest tonic, major first among scores within 1e-9); `legacy_key`/`legacy_score`
  keep today's first-strictly-better rule. Red-team #2: over 4,094 equal-weight pitch-class subsets the two keys differ
  in 42 (kk) and 198 (temperley); the legacy key also depends on the duration unit (temperley {C, D}: G major in ticks,
  A minor in beats), the D7 key does not.
- Runner-up (red-team #6): first in D7 order among the best-scoring keys other than `key`; agrees with MG-728's
  reading RD8 as stated in MG-728's spec (12b: C major).

## R5. Undefined input

- Decision (lead M3, red-team #7): `empty` iff the final weighted vector sums to 0 (this includes zero-duration notes);
  `flat_distribution` iff it sums to more than 0 and all 12 entries are equal; both evaluated after bass weight and
  boost. `key` null; the legacy fields keep C major, 0.0.

## R6. Golden record and equality

- Decision: capture `tonic`, `mode` and the score's IEEE-754 bit pattern (hex) per composition and evidence variant
  into tests/r6/theory/key/shipped_golden.txt with the equivalence program's `capture` mode, run on the unchanged code
  before analysis.cpp is edited; commit it in its own commit so the history shows it predates the module. Bit-exactness
  is claimed for /fp:precise MSVC builds only (red-team #12).

## R7. Chord-map variants for the invariance test

- Decision: per composition, variants: chord map removed; last chord root set to each of the 12 pitch classes (11
  changes); chord map replaced by a fixed I-IV-V-I in C spanning the same length; compare `toJson(result).dump()`
  strings. Compositions without a chord map get one added (all variants).

## R8. Single-estimator scan

- Decision (red-team #10): `core.r6_key_modes` scans src/ and include/ (repo root passed as argument), normalising
  whitespace and trailing `.0`, for the first five values of each of the four profile vectors and for the 24-key
  rotation idiom; each may occur only in src/analysis/key_estimate.cpp. A planted copy in a temporary directory proves
  the scan detects it.

## R9. Bass role and file format

- Red-team #4: SMF import sets TrackRole::Bass only through inferRole on GM programs 32-39; the MG-725 `.mid` fixtures
  carry no program change, so `bass_weight` is a no-op on them, while `.mgl` `ROLE BASS` tracks are weighted. Decision:
  state it (FR-007), test the `.mid`/`.mgl` pair at 1.0, and require reference comparisons at 1.0 with the input format
  stated.
