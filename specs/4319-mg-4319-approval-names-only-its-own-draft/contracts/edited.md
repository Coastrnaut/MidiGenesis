# Contract: `edited` in `studio revision show` and `studio history list`

| The approved version and its draft | `edited` |
|---|---|
| equal contents | `false` |
| same music; locks or the song's copy of the plan text differ | `false` (before: `true`) |
| music differs (notes, timing, velocity, tempo, tracks, chords, sections) | `true` |
| contents differ and one of the two can't be read | the field is left out |
| the version names no draft | `draft`, `draft_role`, `draft_model` and `edited` are left out, as before |

The other fields and their order don't change.
