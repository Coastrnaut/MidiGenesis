# Contract: `chart lint` and `midi-export` warnings

Text, one line for each finding.

- The three new warnings, in both commands on standard error, where MG-4576 prints too: `warning CODE: PLACE: TEXT`.
- An unplayed control stays where it's printed today, and the place goes in front of its text. `chart lint`, standard output: `CODE line N: PLACE: TEXT`. `midi-export`, standard error:
  `warning CODE: line N: PLACE: TEXT`.

JSON of `chart lint` (`mg.chart.lint/1`): `findings` and `unplayed_controls` as today; each finding also has `place`. New list `warnings` with the
other three codes:

```json
{"code": "chart.mute.more_lanes", "severity": "warning", "line": 16,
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
{"code": "chart.song.silence", "severity": "warning", "line": 0, "last_song_bar": 3, "seconds": 4.0, "next_lane": "LEAD",
 "place": {"lane": "ALL", "section": "A", "section_bar": 2, "song_bar": 2, "places": 1}, "message": "..."}
```

All steps in the message are the pattern's own steps. For `BEND 3 0 > -2 1` with `unit=4` it says `falls back to 0 at step 4`, `rings to step 5` and
`add BEND 4 -2 > -2 0.92`.

When no bend in the pattern can hold the note, the JSON has no `suggested`, and the message ends with "No bend in this pattern can hold it. End the note with the pattern, or make the pattern longer."

| Bend | Note | Suggested |
|---|---|---|
| `BEND 9 0 > -2 4` | steps 1 to 16, ends at 17 | `BEND 13 -2 > -2 3.7` |
| `BEND 5 0 > 1 2` | steps 1 to 8, ends at 9 | `BEND 7 1 > 1 1.7` |
| `BEND 9 0 > -2 4`, pattern `late=50` | ends at 17.5 | `BEND 13 -2 > -2 4`: to the pattern's end; back at 17.25, 30 ticks before the note ends |
| `BEND 9 0 > -2 2`, pattern `late=50` | steps 1 to 12, ends at 13.5 | `BEND 11 -2 > -2 2.2` |
| `BEND 5 0 > -2 2`, `unit=2` | pattern steps 1 to 8, ends at 9 | `BEND 7 -2 > -2 1.85` |
| `BEND 3 0 > -2 1`, `unit=4` | pattern steps 1 to 4, ends at 5 | `BEND 4 -2 > -2 0.92` |
| `BEND 1 0 > 1 1`, `unit=6` in 6/8 | pattern steps 1 to 2, ends at 3 | `BEND 2 1 > 1 0.95` |
| `BEND 5 0 > -2 4`, 6/8, pattern `late=50` | steps 1 to 12, ends at 13.5 | `BEND 9 -2 > -2 4`: to the pattern's end |
| `BEND 13 0 > -2 4`, two bars, `CHART 3` | bar 1 step 13 to bar 2 step 5 | `BEND 2:1 -2 > -2 3.7` |
| the same in `CHART 2` | the same | after a line `BAR 2`: `BEND 1 -2 > -2 3.7` |
| `BEND 9 0 > -2 4` in a pattern of one bar | 20 steps, rings past the pattern | none |

Silence bars: every bar of which the silence covers more than 12 ticks. Notes in bars 1 and 4: bars 2 to 3. First note in bar 3: bars 1 to 2. Inside one bar: that bar. MG-4577 uses the
same function.
