# Data model

- **Finding**: part id, start and end tick, kind, transposition, stretch, added and kept notes, first passage note, voice,
  first or second reading.
- **Rate**: `hits`, `n`, `rate`, `low`, `high`; the last three null when `n` is 0. 0 <= hits <= n.
- **Transform row**: `transform`, `planted`, `refused`, `coincident`, `recall`, `false_positive_untouched`,
  `false_positive_other_passage` (each a rate), `songs` (`all_found`, `any_false_untouched`, `any_false_other`: rates over
  songs with at least one planted case).
- **Voice row**: `voice` (`top`, `middle`, `lowest`, `only`), `recall`. The voice of a planted copy is its place among the
  notes that sound in its part at its onsets; `only` when it is alone.
- **Finding row**: `kind`, `half` (`odd`, `even`), `holds` (a rate).
- **Report**: `schema` `mg.planted_rates/1`, `songs`, `detectors[]` (`name`, `transforms[]`, `voices[]`, `findings[]`),
  `not_established[]`.
- **Kind that belongs to a transform**: transpose: transposed; re_rhythm: re_rhythmed; ornament: varied; reharmonise:
  reharmonised; fragment: fragmented; augment: augmented; inner_voice: transposed, or exact and reharmonised when the copy
  is not moved by an octave.
