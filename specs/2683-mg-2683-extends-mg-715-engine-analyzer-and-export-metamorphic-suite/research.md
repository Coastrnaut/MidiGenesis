# Research: Whole-song key metamorphic suite (MG-2683)

## R1 Where the whole song comes from

- Decision: `composeSong` with a `ComposeRequest` that sets only title, preset, seed and key.
- Rationale: it is the song engine that `midigenesis generate` uses; every other option keeps its default, so the pair
  differs in the key only.
- Alternatives: MGL documents compiled from text (no engine arrangement steps; MG-715 export already covers compile);
  CLI runs (slower, not Qt-free core).

## R2 Matching tracks

- Decision: by track name; a name present in one song only is a failure.
- Rationale: the song engine names tracks from the preset roles, which do not depend on the key.

## R3 Guitar range

- Decision: [40, 76], the range of the MG-884 voicing exemptions, for every Guitar-role track, in both keys.
- Rationale: one documented range already reviewed in the engine suite; the ledger asks for "within range".

## R4 Failures and exemptions

- Decision: a failing `song_transpose_equivariant` row needs an entry in a fixed, reviewed song exemption table (pair id and
  track, reason, bound). Bounds: `grid_range` (onsets, durations, velocities and count exact; pitch inside a stated range)
  and `pitch_class` (as grid_range, pitch = the moved pitch modulo 12 within one octave).
- Rationale: the same audit as MG-884 (unexplained failure, stale exemption, bound violation), so no failing row can pass
  silently.
- Measured result: recorded in the implementation notes below after the first run.

## R5 Matrix completeness (AC-3)

- Decision: the expected row count is computed from the composed tracks (one row per pitched track, one per drum track, one
  more per guitar track); the table must have exactly that many rows, and the recorded file is compared row by row.

## Implementation notes

(Filled after the first measured run.)
