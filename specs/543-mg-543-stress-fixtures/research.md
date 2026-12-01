# Research: MG-543 Stress fixtures

Sources S752 (Library of Congress SMF format description), S753 (O'Neill, PCG technical report).

## Generator

- Decision: keep the MG-430 seeded linear congruential generator (high bits) and pin its exact output with a
  fingerprint per case.
- Rationale: stress cases need reproducibility, exact counts and coverage of ranges, not statistical quality; S753
  describes plain LCGs as fast but statistically weak, which is irrelevant here and the fingerprint detects any change.
  Keeping the generator preserves MG-430/431/542 content (FR-008).
- Alternatives: PCG or mt19937 (better statistics, would change existing content); stored fixture files (large, not
  reviewable; rejected by the clarification).

## Interchange format

- Decision: the tool writes a Standard MIDI File of any case; the check re-imports SMF bytes and compares per-track
  counts.
- Rationale: S752 describes SMF as the wrapper for MIDI sequence data with header and track chunks; it is the format
  other tools open. Re-import through the project's own SMF reader proves the counts survive.
- Limit: 1,000,000 notes = 2,000,000 note events, below the reader's 4,000,000-event limit.

## Bounds

- Decision: refuse > 2,000,000 notes or > 1,000 bars before allocation; reserve storage exactly.
- Rationale: twice the largest case leaves room for experiments while bounding memory (~2M x note size).

## Originality

- Decision: the generator uses only code constants and a seed; provenance statement in the research note; test that
  different seeds give different fingerprints.
