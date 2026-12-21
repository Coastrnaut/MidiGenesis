# Data model

`mg.song_spec/1` (JSON). Unknown fields are refused.

| Field | Rule |
|---|---|
| `schema` | `mg.song_spec/1` |
| `title` | 1 to 64 characters |
| `preset` | 1 to 64 characters |
| `mood` | 1 to 4 texts |
| `tempo` | whole number, 40 to 240 |
| `key` | a key of the plan language, for example `D_MINOR` |
| `meter` | `4/4`, `3/4` or `6/8` |
| `form` | 1 to 32 sections: `name` (unique), `type`, `bars`, `energy` 0 to 1, `texture_change` up to 100 characters, required except for the intro |
| `harmony` | one entry per section type: `section_type`, `loop` (chords split by a bar line), `bars` (4 = number of chords groups) |
| `hook_words` | up to 200 characters |
| `parts` | 1 to 16: `part` (unique name), `role`, `engine` or `THEME`, `register` `low..high` (not for drums and percussion), `program` 0 to 127 (optional) |

A finding has a rule, a place (`form[2]`, `parts[0].register`), what was found and what is required. The rules are in the
[contract](contracts/song-spec.md).
