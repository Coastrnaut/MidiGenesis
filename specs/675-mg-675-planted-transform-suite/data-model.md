# Data model: Planted-transform suite (MG-675)

Field-level definitions are in [contracts/planted-labels.md](contracts/planted-labels.md); this page lists the
entities and rules.

- **PlantRequest**: `songId` (string), `transform` (one of seven names), `level` (1..4), `seed` (uint64).
  Validation: unknown name -> `transform.unknown`; level outside 1..4 -> `transform.bad_level`.
- **Source passage**: top-voice skyline notes of a bar-aligned window of 1, 2 or 4 bars (first width that qualifies; 3..16 notes; ornament also needs `level` notes of at least
  ppq/2). None -> `transform.no_source`.
- **Planted occurrence**: transformed notes placed at a bar-aligned window in the target track (top voice; inner voice
  for `inner_voice`). Window must not overlap the source window, must end within the song, must not touch locked notes,
  locked tracks or locked chords. None -> `transform.no_target`; no inner voice -> `transform.no_inner_voice`.
- **Changes**: removed notes (target track, overlapping window), replaced chords and moved accompaniment notes
  (reharmonise).
- **Label document** (`midigenesis.r6.planted_labels.v1`): request, params, hashes, source, occurrences, changes.
- **Planted set** (`midigenesis.r6.planted_set.v1`): per song, 28 plantings (label or refusal).

Relationships: one PlantRequest + one input song -> one output song + one label document. One song -> one planted
set file. The verifier relates (input, output, label) and returns problems.

Lifecycle: none (pure function; files are regenerated, never edited by hand).
