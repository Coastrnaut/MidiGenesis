# Data model: v4 target check range gate is parent-relative

## LaneRange (per song, per lane name)
- `notes`: number of out-of-range notes (non-drum tracks of that name, summed).
- `margin`: largest semitones past the broken bound over those notes (0 when none).
- Built from the same bounds as the range fault family; a song without range configured has no summary.

## Range gate row of a v4 check
- status `pass` | `fail` (`not_measured` when range is not configured).
- detail: list of `{lane, v1_notes, v4_notes, v1_margin, v4_margin, kind}` for failing lanes, kind `added` (more notes)
  or `widened` (larger margin); empty list on pass.
- Rule: fail iff some lane has v4_notes > v1_notes or v4_margin > v1_margin.
