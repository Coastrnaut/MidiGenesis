# Research: Song-level theme stream

## R1 Stream key
- Decision: lead ENGINE cells use `root.substream("mgl/<track>/song_theme")` (Position keys: `mgl/t<i>/song_theme`) for the
  engine run; the variation, tension and tension-shape substreams keep `cellKey(cell) + "/..."`.
- Rationale: engines draw their motif first from the stream they receive, so one stream per track makes each section start
  from the same drawn idea, while the section-local shaping stays distinct per section.
- Alternatives: copying the first section's notes into later sections (that is THEME tiling, already in MGL); seeding by
  song seed only (would also change non-lead tracks).

## R2 Phrase labelling
- Decision: two-bar phrases from each section start; descriptor = onsets relative to the phrase start + successive pitch
  intervals (top note per onset); compare with the track's earlier distinct phrases in song order (exact → same letter;
  same onsets or >= half the intervals equal → letter with prime; else next letter). Empty phrase `-`.
- Rationale: transposition-invariant and cheap; readable output (A A' B).
- Alternatives: MG-680 development detector per phrase (heavier, typed output not needed for a structure summary).

## R3 Surfaces
- Decision: `--song-theme` on `mgl compile`; stderr lines `phrase structure: <track> <section>: <labels>`; metadata
  `mgl.theme_stream=song`; reproduce reads it (same pattern as `mgl.follow_chords`).
- Alternatives: an MGL directive (grammar change, out of scope).
