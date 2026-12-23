# Contract: new chart check findings (MG-4187)

All findings come out of `midigenesis_ws studio chart check FILE --dialect funk|industrial --json` (field `findings`), the export
summary of `midigenesis midi-export` (stderr lines and `warnings=`/`unplayed_controls=`), and `midigenesis chart lint` (warnings
marked "unplayed" only). Messages start with `line N: `. No finding is an error; `accepted` is unchanged.

| Code | Severity | Unplayed control | Versions | Message (shape) |
|---|---|---|---|---|
| `chart.note.over_kit` | note | no | 1, 2, 3 (funk; industrial own drum lanes too) | `note: KIT over removes <n> note(s) of pattern <p> on <lane>[, ... and ...] in bar <n>\|bars <a>-<b>: over clears every drum lane, and these patterns stand above the KIT use in this section, so they do not play there. Write them after the KIT use to keep them.` |
| `chart.note.layer_skipped` | note | no | 1, 2, 3 | `note: LAYER into <to> is left out of section "<s>": pattern <p> already plays on <to> there. To hear both, write the derived line in the section (<to> from <from>) or move that pattern to another lane.` |
| `chart.mark.exact_ignored` | warning | yes | 1, 2, 3 | `line N: <mark> has no effect on an N line: an N line plays the length and the loudness written in its own fields (step:length:notes:loudness). Write a higher loudness in the last field or a shorter length in the second instead.` |
| `chart.option.len_unused` | warning | yes | 1, 2, 3 | `line N: len=<x> on pattern <p> has no effect: len= sets the length of G hits and S lines only, and this pattern has none (M and N lines carry their own lengths, drum rows theirs). Write the lengths on its lines instead, or leave len= out.` |
| `chart.option.copy_unused` | warning | yes | 1, 2, 3 | `line N: <opts> on the copy <p> = <base> has\|have no effect: the copied notes keep the loudness and the length they have in <base>, and the copy has no lines of its own. Write vel= on the section's use instead (as in 1 <p> vel=-8), or write new lines in the copy.` |
| `chart.swing.compound_metre` | warning | yes | funk 1, 2, 3; industrial 3 (where swing is read) | `line N: <what> has no effect: swing is not played in 6/8, 9/8 or 12/8, and the music it reaches here is in <metres>. Leave it out, or write the music in a metre that swings, such as 3/4 or 4/4.` |
| `chart.velocity.not_carried` | warning | yes (unchanged) | 1, 2 | as before, but now also lists an M line whose own `@` comes after its first note, names the carrier before the first listed line and says "no @ of their own before their first note" |

Rules versions: version-1 charts `mgchart-check/7`, version-2 `mgchart-check/8`, CHART 3 `mgchart-check/9`.

Invariant: for every chart, the MIDI bytes written by `midi-export` are the same as before this feature.
