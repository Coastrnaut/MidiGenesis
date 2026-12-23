# Data model: MG-4132

## CandidateRecord (mg_core)

| Field | Change |
|-------|--------|
| id | unchanged rule: SHA-256 of recordText |
| baseHash, resultHash | unchanged: note hashes |
| resultContent | new, optional: SHA-256 of the result's canonical JSON without nextId; set only when the result differs from its base in a kind other than notes |

recordText: today's lines; `result-content <hash>` after `removed` only when resultContent is set.

## Change kinds (fixed order)

notes, articulation, controllers, tempo or metre, key, sections, chords, tracks, locks, other, plan, intent constraints
(twelve; the last two come from the envelope beside the score, FR-002).

- notes: the note hash differs.
- articulation: a note kept by id with the same start, length, pitch and loudness differs in articulation, release
  loudness or motif.
- controllers: a track's controller and bend events differ.
- tempo or metre: the tempo or metre map, or whether the tempo is declared.
- key: the key, its changes, or whether it is declared.
- sections / chords: their lists with lock flags left out.
- tracks: the track list without notes, controllers and lock flags.
- locks: lock flags of tracks, notes, sections and chords, and the region lock list.
- other: any remaining difference except the id counter. The chart's stored text and its hashes (metadata keys
  starting "mgchart.") follow every chart edit, so they count only when nothing else differs (a chart edit of
  controllers reads "controllers"; a chart text change alone reads "other" and is still refused by Undo).

## Saved record (mg.candidate/2)

`resultContent` is written only when set and read as optional; records without it read as before.
