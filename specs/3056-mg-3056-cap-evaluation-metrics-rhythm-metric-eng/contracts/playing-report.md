# Contract: playing report

`playing`: {`tracks`: [...], `left_out`: [track names], `bounds`: {...}}

- Track: `track`, `role`, `notes`, `sounding`, `pedal_held`, `shortened`, `rest` (0 to 1), `rests`, `shortened_notes`, `longest_rest_beats`.
- `bounds`: `rest_from_beats` 1, `short_rest_from_beats` 0.5 (and longer than the note before), `pedal_down_from` 64 (controller 64), `kind` "convention, not measured".
- MG-2999 adds further fields to both.
