# Research: Theme recurrence for MGL songs (MG-615)

Evidence: `docs/lab/engineering-plan.md` EP-3; `docs/lab/songs/TRIAL.md` finding 5 (the metric reads 0 for every MGL
song; the lab scripts read the missing value as 0, and the metric is weighted 1 in every default composite profile).
No new external sources are needed (no S1160-S1169 IDs used): the change is a measurement fix inside existing code.

## R1 - Where motifs and tags come from today
- Decision: tag in the compiler's theme tiling loop (step 4 of `mgl::compile`) and register motifs there.
- Rationale: the tiling loop is the only place that knows which theme produced a note; the song engine already sets
  `Note::motifId` the same way (`generators/melody.cpp`), so analysis needs no new concept.
- Alternatives: infer motifs in analysis by pattern matching (rejected: pattern discovery is a non-goal and would also
  fire on imported MIDI); tag in a post-pass by matching origins (rejected: Cell origin is not kept per note).

## R2 - Which motif is "main"
- Decision: the recorded motif present in the most sections; ties go to the first recorded.
- Rationale: plans list verse tunes and hooks in arbitrary order; "first motif" would score the verse tune of a
  verse/chorus song. For one-motif compositions (song engine, metric fixtures) the result is identical, so frozen
  baseline values (c_major_song 1.0, reference_trance 0.5) stay.
- Alternatives: union of all motifs (rejected: rewards many single-use themes); a declared MAIN keyword (rejected: needs
  grammar change, owned by other Round 5 work).

## R3 - Unknown when nothing is tagged
- Decision: unknown with reason "no notes tagged with a motif" when motifs exist but no note carries any motif id.
- Rationale: a declared but unplayed motif is no evidence of absence of recurrence in the music.

## R4 - Degrees of an MGL motif
- Decision: pitched notes only, diatonic degree offsets relative to the first pitched note in the composition's start
  key (chromatic notes take the scale degree below); durations are the notes' tick lengths; provenance
  `mgl theme NAME mot1-...` or `mgl phrase NAME mot1-...` (content identity from `mgl::motifIdentity`).
- Rationale: matches the `MotifDef` contract (scale-degree offsets + durations) used by the motif lane; exact pitches
  and rests remain in the MGL source.

## R5 - Fixture hashes
- MIDI: unchanged (export ignores motifs) - asserted by `test_mgl_corpus` hashes and the compiler reference MIDI hash.
- Score/project JSON of compiled plans that play a theme changes (new `motifs[]` entries and `motifId` on tiled notes).
  Any test that pins such a hash is updated explicitly and listed in the evidence (`hash-changes.md`).
