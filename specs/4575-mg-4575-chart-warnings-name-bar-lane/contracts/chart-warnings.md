# Contract: `chart lint` and `midi-export` warnings

Text, one line for each finding, in the form of the export's other warnings: `warning CODE: PLACE: TEXT`. For `chart.control.outside` the text after the place is today's, with `line N` in it.

JSON of `chart lint` (`mg.chart.lint/1`): `findings` and `unplayed_controls` as today; each finding also has `place`. New list `warnings` with the
other three codes:

```json
{"code": "chart.mute.more_lanes", "line": 16,
 "place": {"lane": "PERC", "section": "A", "section_bar": 2, "song_bar": 2, "places": 1},
 "lanes": [{"lane": "PERC", "notes": 8}], "message": "..."}
```

| | Unplayed control | The other three |
|---|---|---|
| `chart lint` exit code | 5, as today | no effect |
| `--strict-warnings` | refuses, as today | no effect |
| stored with a factory song | as today | not stored |
| in `midi-export` | where it stands today | after the last possible refusal |
| counted in `warnings=N` | as today | no |

```json
{"code": "chart.song.silence", "line": 0, "last_song_bar": 3, "seconds": 4.0, "next_lane": "LEAD",
 "place": {"lane": "ALL", "section": "A", "section_bar": 2, "song_bar": 2, "places": 1}, "message": "..."}
```

| Bend | Note | Suggested |
|---|---|---|
| `BEND 9 0 > -2 4` | steps 1 to 16, ends at 17 | `BEND 13 -2 > -2 3.7` |
| `BEND 5 0 > 1 2` | steps 1 to 8, ends at 9 | `BEND 7 1 > 1 1.7` |
| `BEND 9 0 > -2 4`, pattern `late=50` | ends at 17.5 | `BEND 13 -2 > -2 4.2` |
| `BEND 13 0 > -2 4`, two bars, `CHART 3` | bar 1 step 13 to bar 2 step 5 | `BEND 2:1 -2 > -2 3.7` |
| the same in `CHART 2` | the same | after a line `BAR 2`: `BEND 1 -2 > -2 3.7` |
| `BEND 9 0 > -2 4` in a pattern of one bar | 20 steps, rings past the pattern | none |

Silence bars: every bar of which the silence covers more than 12 ticks. Notes in bars 1 and 4: bars 2 to 3. First note in bar 3: bars 1 to 2. Inside one bar: that bar. MG-4577 uses the
same function.
