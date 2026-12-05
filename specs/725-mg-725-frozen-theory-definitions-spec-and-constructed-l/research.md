# Research: MG-725 frozen theory definitions and constructed fixtures

Input: RP-183 (`docs/lab/eng-support/theory-definitions/`: definitions.md, fixture-cases.md, README.md with 14 sources
and their access status). The frozen spec cites primary sources directly; RP-183 is cited only as the place where the
access checks were made.

## R1 Rule readings (lead decisions, reversible)

| id | Decision | Rationale | Alternatives considered |
|---|---|---|---|
| D1 | Crossing needs >= 2 consecutive inverted onsets of the pair; `hn.crossing_one_onset` stays a hard negative (tag `strict`). | MG-725 names one-onset crossing as a near miss; the sources set no duration, so a persistence threshold is a convention either way. | Strict reading (any inverted onset), which would turn the named negative into a positive. |
| D2 | Hidden fifths/octaves: no finding if at least one outer voice moves by step (Huron 2001, rule canon and D22). Lower-voice-only step cases are tagged `upper_step`. | MG-725 names Huron 2001 as the voice-leading source. | Upper voice must step (textbook form, not in the open sources read); no exception (OMT first species). |
| D3 | IAC broad (Hutchinson 13.1): inverted V, vii° or tonic not on top give IAC with `iac_reason`. | Decidable from chord labels and voices; the narrower OMT reading is recoverable by filtering `iac_reason`. | OMT: only sol-do bass motion is authentic. |
| D4 | Parallel only; contrary consecutive fifths/octaves are hard negatives tagged `consecutive`. | MG-725 lists contrary fifths and fifth-to-twelfth contrary as near misses. | Huron's stricter consecutive rule; a separate info-level rule (deferred, not in scope). |
| D5 | Any rest of either voice between two onsets breaks the pair transition (convention). | Simple and matches the named near miss "fifths across a rest"; no source gives a duration threshold. | A minimum rest duration. |
| D6 | Pearson correlation for KK and Temperley; Euclidean distance over sum-normalised vectors for AS. | Matches each source's stated procedure (AS abstract: Euclidean distance); no label depends on it. | One function for all profiles. |
| D7 | Tied when within 1e-9 (absolute; the red team showed rounding is not portable); report all tied keys, `tied: true`; pick lowest tonic pitch class, major before minor; flat or empty input gives `key: null` with reason `flat_distribution` / `empty`. | Deterministic, never invents a key. | Random or first-found tie-break. |
| D8 | Commit the development split; regenerate the test split and key set on demand, pinned by group and set hashes. | ~39,000 small files would slow every slot and gate worktree checkout; regeneration is byte-identical with a version-stable PRNG. | Commit everything; commit nothing (the core test needs files in every preset). |

## R2 Gaps kept explicit

- Albrecht-Shanahan 2013 profile values: only one open implementation, two unexplained variants; the paper was not read.
  The frozen spec lists variant 1 marked GAP and assigns verification to MG-736. No fixture label uses them.
- The identifier "temperley" in music21 and justkeydding names the Kostka-Payne 2007 corpus profile, not Temperley 1999;
  the frozen spec names profiles by work and year only.
- No SATB range values are claimed (Hutchinson's figure was not transcribed); fixture profiles are conventions.
- Huron 2001 does not cover tendency tones or cadences; those rules cite Open Music Theory and Hutchinson.

## R3 Generator technique

- Decision: randomized depth-first search on a quarter-note grid with a fast local step check, plants as fixed or
  filtered grid states, then an exhaustive event-based detector over the note list as the acceptance check.
- Rationale: splicing a plant into a finished background (RP-183 proposal) produces many unplanted instances at the
  splice boundary and a low acceptance rate; constraining the search around the plant keeps rejections rare, while the
  independent detector keeps the guarantee (labels still come from the plant, never from the detector).
- Alternatives: hand-written templates transposed to 12 keys (too little variety); pure rejection sampling (too slow).

## R4 PRNG and determinism

- Decision: `RandomStream` (xoshiro256**) from `scripts/experiments/stats.py`, which matches the core generator.
- Rationale: Python's `random` module is not guaranteed stable across versions for every method; the fixtures must
  regenerate byte-identically wherever the check runs.

## R5 Formats

- SMF type 1, PPQ 480, conductor track (tempo 120, 4/4), one named track per voice in role order, no key signature
  (the key is a label, not an input). Plain JSON note list (voices, notes, chords, phrase ends, profiles; the key is
  given only for rule passages, where the rules take it as input). MGL: one track per voice playing a THEME with MOTIF and
  RHYTHM, HARMONY with chord symbols, KEY; written only when every duration is a plain MGL duration.
