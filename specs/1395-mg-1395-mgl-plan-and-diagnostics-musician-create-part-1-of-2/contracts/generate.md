# Contract: `midigenesis generate --bars N --meter N/D` (MG-1395)

| Case | Exit | Error |
|---|---|---|
| `--bars` not a number, `--meter` not N/D | 2 | names the option |
| total over 2048 or below one bar per section | 5 | `[song.bad_length]` with the range |
| metre outside 1..64 over 1, 2, 4, 8, 16, 32, 64 | 5 | `[song.bad_meter]` |

Nothing is written in these cases. The result line keeps its form: `wrote FILE bars=48 ...`.

Saved settings (`request` of a project, generation_settings.json) get `"totalBars": 48` only when a length was stated;
`"meter"` is there as before.

Fit: group size g = 4 if the length is a multiple of 4 and gives every section one group, else 2 by the same rule, else 1.
Every section gets at least one group; the rest follows the form's proportions, largest remainder first, ties to the
earlier section.
