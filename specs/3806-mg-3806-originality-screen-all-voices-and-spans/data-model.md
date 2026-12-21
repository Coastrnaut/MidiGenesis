# Data model: MG-3806

- **Line**: `tracks` (one name, two names, or `*` for all pitched tracks), `voice` (`top1`, ... ), notes in onset order.
- **Span** (reference hit or short match):
  - `source`: label of the reference
  - `song`, `reference`: `tracks` (the tracks whose notes are in the passage), `voice`, `start_tick`, `end_tick`, `bars`
    [first, last], counted from 1
  - `notes_equal`, `notes_changed`, `transposition` (semitones, song minus reference)
  - `beats`: from the first onset to the end of the last note in the reference
- **Reuse**: `first` and `again`, each like `song` above; `notes_equal`, `notes_changed`, `transposition`, `beats`.
- **Minimum**: `notes` 8, `beats` 8, `pitches` 3.
- **Tolerance**: `changed_in_a_row` 2, `changed_share` 0.25, `seed_notes` 4, `rhythm` "not compared", `added_or_removed`
  "end the passage".
- **Baseline**: `name` `piano_roll_cosine`, `version` `mg-3806/1`, `rule`, `status` (`computed`, `absent`), `reason` when
  absent, `entries` [{`source`, `similarity` or `reason`, `transposition`, `offset_beats` (from the start of the
  song to the start of the reference)}].

Rules:

- One span per reference and place: when two lines give passages that overlap in both songs, the one with more equal
  notes is kept; then the one that starts first; then the order of the lines.
- Order: source order, then most equal notes, then song start, then reference start. At most 64; `dropped` counts the rest.
- A passage below the minimum is counted in `short_matches` when it has at least 4 equal notes; the longest one of each
  reference is listed in `longest_short`.
