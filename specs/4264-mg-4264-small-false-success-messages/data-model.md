# Data model: MG-4264

## Left-out track (`midi::LeftOutTrack`, list `SmfFile::leftOut`)

| Field | Meaning |
|---|---|
| number | position in the file, counted from 1 |
| name | the first track name in it, readable text; empty when it has none or it cannot be read |

The list has at most 256 entries. `SmfFile::tracksLeftOut` stays the full count. Neither is written to a file.

## Reply fields

All of them are absent when there is nothing to say. See [contracts/messages.md](contracts/messages.md).

| Command | Field or line |
|---|---|
| `chart-import` | entry `chart.import.tracks_left_out` in `losses`, with `left_out` |
| `studio album add-track --song` | entry in `warnings` |
| `song-from-source` | line `note: arrangement.role_missing: ...` |
| `studio song create` | `result.unused_words`, entry in `warnings` |
| `mgl fill` | `note` |
| `score-check`, `validate`, `export` | entry of kind `part_missing` under what was not read |

No state changes.
