# Data model: `mg.theory.voice_details/1`

- `style`: `none` or `power_chords`.
- `split_parts`: `{track, name, lines}` for each part read as more than one line.
- `voice`: the version 2 report (`mg.theory.voice_report/1`) without the intended findings.
- `intended`: findings in the same form, moved out of `voice`.
- `pairs`: `{higher, higher_track, lower, lower_track, ordered, moments, crossings, crossing_share, mean_distance}`. `ordered` is false for equal
  medians; then `crossings` and `crossing_share` are `null`. `crossing_share` and `mean_distance` are `null` when `moments` is 0.
  Order: higher track, then lower track.
- `leading_tone`: `{applies, left_out, modes_left_out}`; `applies` + `left_out` = metric leading-tone findings.
