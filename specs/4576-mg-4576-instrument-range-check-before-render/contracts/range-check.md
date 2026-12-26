# Contract: range warnings

`midigenesis chart lint FILE --dialect D [--keymap MAP [--kit KIT]] [--json]` and `midigenesis midi-export FILE ... [--keymap MAP [--kit KIT]]`.

- Exit codes stay. A map or kit that can't be read: exit 3 for a missing file, 4 for bad content. `--kit` without `--keymap`: usage error, exit 2.
- Lines on standard error: `warning CODE: PLACE: TEXT`, then `note: TEXT` for lanes, kit and map. Standard output stays as it is.
- `midi-export` reads map and kit before it writes, and prints the lines after its last possible refusal, only with a finding or a map. Its help says: no range line doesn't mean that every note sounds. With `--reader-check`,
  `--keymap` and `--kit` are usage errors.
- JSON entry in `warnings`: `{"code": "chart.range.instrument", "severity": "warning", "line": 6, "message": "...", "lane": "VIBES", "side": "low", "notes": ["E3"], "more_notes": 0, "limit": "F3", "count": 2,
  "song_bars": [1, 2], "more_bars": 0, "place": {"lane": "VIBES", "section": "A", "section_bar": 1, "song_bar": 1, "places": 2}}`; for a kit also `"keymap_lane": "11 Made-up chord guitar"`, without `side` and `limit`.
- JSON top level: `"keymap": {"file": "...", "sha256": "...", "kit": "same" | "other" | "not_compared", "used": true}` if given, with `"dialect"` for a map of the other dialect, and
  `"not_checked": {"range": ["..."], "kit": ["..."]}`.

## The map

Form `mg.kit.keymap/1`, as today. Per lane: `ranges` or `keys` (sounded), `probed` (tested), `shift`. The kit: `sources.kit_file.sha256`.

| Key, after the shift | State |
|---|---|
| in `ranges` or `keys` | sounds |
| in `probed`, not in the above | silent: `chart.range.kit_silent` |
| neither, or the lane has no `probed` | not tested: `chart.range.kit_untested` |

Lane: exact code, else exact track name, else equal lane number, all from the dialect's list. Never words, never the chart's `name=`.

## Examples (funk, made-up map)

Lane "11 Made-up chord guitar": `ranges` 40 to 80, `probed` 40 to 84.

| Example | Named |
|---|---|
| VIBES E3 F3 F6 F#6 | E3 low, F#6 high |
| GTR G#5 (80) and A5 (81), no map | nothing |
| GTR G#5 (80) and A5 (81), the map | A5 silent; G#5 not |
| GTR C6 (84), the map | C6 silent |
| GTR C#6 (85), the map | C#6 not tested |
| GTR F6 (89), the map | F6 high for the instrument (its range ends at E6), so not named again for the kit |
| GTR D#2 (39), the map | the same, low |
| the map without `probed`, GTR A5 (81) | A5 not tested |
| two lanes with number 11 | GTR not checked against the kit |
| only "09 Synth bass" in the map, notes on BASS | BASS not checked against the kit |
| the kit's file has another hash | one line; nothing from the map |
| KICK, any | nothing for the instrument |
