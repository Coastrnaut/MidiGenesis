# Data model: MG-2651

- PlantedLabel {type, track, bar (1-based), beat (1-based), semitones, noteIds}.
- LabelCheck {mismatches [missing|type|locator|semitones|note_change], finding?}.
- AlbumSong {album, id, song, holdsMotif}.
- AlbumTrace {songs [{id, album, hits}], falseHitsWithin, falseHitsAcross, unlabelledWithin, unlabelledAcross,
  rateWithin?, rateAcross? (null when no unlabelled songs)}.
- DetectionError {labelled, misses, unlabelled, falseHits, missRate?, falseHitRate?, chance {patterns, seed, pairs, hits, rate}}.
- Claim {kind "static", fixture (non-empty), evidence [test names]}.
- InversionHit {class "inverted", type, track, bar, beat, startTick, endTick}.
