# Contract: new chart check findings (MG-4187)

All findings come out of `midigenesis_ws studio chart check FILE --dialect funk|industrial --json` (field `findings`), the export
summary of `midigenesis midi-export` (stderr lines and `warnings=`/`unplayed_controls=`), and `midigenesis chart lint` (warnings
marked "unplayed" only). Messages start with `line N: `. No finding is an error; `accepted` is unchanged.

| Code | Severity | Unplayed control | Versions | Message (shape) |
|---|---|---|---|---|
| `chart.note.over_kit` | note | no | 1, 2, 3 (funk) | `KIT over removes <n> note(s) of pattern <p> on <lane>[; ...] in bars <a>-<b>; the hand drums placed above it in this section do not play there. Place <p> after the KIT use to keep them.` |
| `chart.note.layer_skipped` | note | no | 1, 2, 3 | `LAYER into <lane> is left out of section <s>: pattern <p> already plays on <lane> there.` |
| `chart.mark.exact_ignored` | warning | yes | 1, 2, 3 | `<mark> has no effect on an N line; the loudness and the length are the N line's own fields (N bar:step:notes:vel).` |
| `chart.option.len_unused` | warning | yes | 1, 2, 3 | `len=<x> on PAT <p> has no effect: it reaches only G hits and S lines, and this pattern has only M lines and drum rows.` |
| `chart.option.copy_unused` | warning | yes | 1, 2, 3 | `<opt> on the copy <p> = <base> has no effect: the copied notes keep <base>'s loudness and length. Use vel= on the section's use, or add lines to the copy.` |
| `chart.swing.compound_metre` | warning | yes | funk 1, 2, 3; industrial 3 (where swing is read) | `swing is not played in <metre>; SWING here has no effect.` |
| `chart.velocity.not_carried` | warning | yes (unchanged) | 1, 2 | unchanged text; now also lists an M line whose own `@` comes after its first note |

Rules versions: version-1 charts `mgchart-check/7`, version-2 `mgchart-check/8`, CHART 3 `mgchart-check/9`.

Invariant: for every chart, the MIDI bytes written by `midi-export` are the same as before this feature.
