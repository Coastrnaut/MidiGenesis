# Data model

`mg.key_phrase/1` (one phrase):

- `first_bar`, `last_bar`: from 1.
- `key`: the module's estimate (`key-estimate.md`), notes only.
- `best`: up to five `{key, score}`, best first; ties in the module's key order; empty when undefined.
- `major_third`, `minor_third`: weight of the two thirds above the estimated tonic; `null` when undefined.
- `mode`: `major`, `minor`, `unresolved` or `undefined`.
- `mode_reason`: `""`, `tie`, `no_third`, `both_thirds`, `empty` or `flat_distribution`.
- `declared`: the declared key at the first bar, or `null` when the song declares none.
- `accuracy`: always `not_measured`.
- `text`: the sentence for people and models.

Section row: `section`, all fields above, `chords`: `{bar, symbol, name}`; `name` is `null` unless the mode is `major` or `minor` and the chord is known.

Validation: `mode` is `major` or `minor` only when the key is untied between modes and that mode's third weighs more.
