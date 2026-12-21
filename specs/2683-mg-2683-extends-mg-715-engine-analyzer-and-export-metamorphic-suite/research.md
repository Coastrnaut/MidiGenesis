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
  track, reason, bound). Bounds: `octave_fold` (onsets, durations, velocities and count exact; pitch = the moved pitch plus
  whole octaves) and `in_moved_key` (every key B pitch class is in the key B scale or the moved pitch class of a key A note).
- Rationale: the same audit as MG-884 (unexplained failure, stale exemption, bound violation), so no failing row can pass
  silently.
- Measured result: see the implementation notes below.

## R5 Matrix completeness (AC-3)

- Decision: the expected row count is computed from the composed tracks (one row per pitched track, one per drum track, one
  more per guitar track); the table must have exactly that many rows, and the recorded file is compared row by row.

## Implementation notes

First run (Release, 1.2 s for 12 songs): 29 rows; 11 hold (every drum row, every guitar range row, jazz and techno
bass); 18 song_transpose_equivariant rows fail exactly. 11 of them keep onsets, durations, velocities and count and differ
only by whole octaves (the register lane fold of the song engine): bound `octave_fold`. 7 differ in pitch choice or
re-voiced timing (bossa_nova lead, folk_waltz guitar and lead, jazz lead and piano, progressive_rock chords, techno pad):
bound `in_moved_key`, which holds on all 7. Every guitar track stays inside [40, 76] in both keys. No engine was
changed; the result is the honest matrix of the current song engine.
