# Data model

| Entity | Fields | Rules |
|---|---|---|
| Direction effect | place (JSON pointer), kind, text, state, changed notes, changed aspects, as meant, reason | state is `acts`, `no_effect` or `not_measured`; aspects are among starts, pitches, lengths, loudness, controllers; `no_effect` always has a warning |
| Ramp ends | section, planned and measured energy at the first and last onset | measured is empty when no common note can be read |
| Heard cadence | bar, section, type, approach and arrival: planned symbol, heard symbol or none, heard notes, same chord | realised: the arrival chord is heard; confirmed: approach (when there is one) and arrival are the chords of the plan |

Nothing is stored. The song metadata `mgl.sound_rules` is `2` as before, or `3` when rules 3 changed a note.
