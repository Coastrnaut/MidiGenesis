# Contract: new chart check findings (MG-4187)

All findings come out of `midigenesis_ws studio chart check FILE --dialect funk|industrial --json` (field `findings`), the export
summary of `midigenesis midi-export` (stderr lines and `warnings=`/`unplayed_controls=`), and `midigenesis chart lint` (warnings
marked "unplayed" only). They also stand in the findings of the MCP tool `chart.check` (an AI that calls it reads the notes) and
in `diagnostics` of `studio chart format`, `studio chart patch` and `studio chart from-score`; the `diagnostics` number of
`studio chart analyze` rises with the two notes of the expander (`chart.note.over_kit`, `chart.note.layer_skipped`). No request
text to an AI changes. Messages start with `line N: `. Every finding is a note (lead's decision 1 of 23 December): for every
existing chart `accepted`, the counts of errors and warnings, `warnings=`, `unplayed_controls=`, the exit codes and the
`--strict-warnings` result are unchanged.

| Code | Severity | Unplayed control | Versions | Message (shape) |
|---|---|---|---|---|
| `chart.note.over_kit` | note | no | 1, 2, 3 (funk; industrial own drum lanes too) | `note: KIT over removes <n> note(s) of pattern <p> on <lane>[, ... and ...] in bar <n>\|bars <a>-<b>: over clears every drum lane, and these patterns stand above the KIT use in this section, so they do not play there. Write them after the KIT use to keep them.` |
| `chart.note.layer_skipped` | note | no | 1, 2, 3 | `note: LAYER into <to> on line <L> is left out of section "<s>": pattern <p> (its use on line <U>, bar <a>\|bars <a>-<b>) already plays on <to> there, and one use on the lane leaves the layer out of the whole section. To hear both, write the derived line in the section (<to> from <from>) or move that pattern to another lane.` |
| `chart.mark.exact_ignored` | note | no | 1, 2, 3 | `line N: <mark> has no effect on an N line: an N line plays the length and the loudness written in its own fields (step:length:notes:loudness). Write a higher loudness in the last field or a shorter length in the second instead.` |
| `chart.option.len_unused` | note | no | 1, 2, 3 | `line N: len=<x> on pattern <p> has no effect: len= sets the length of G hits and S lines only, and this pattern has none (M and N lines carry their own lengths, drum rows theirs). Write the lengths on its lines instead, or leave len= out.` |
| `chart.option.copy_unused` | note | no | 1, 2, 3 | `line N: <opts> on the copy <p> = <base> has\|have no effect: the copied notes keep the loudness and the length they have in <base>, and the copy has no lines of its own. Write vel= on the section's use instead (as in 1 <p> vel=-8), or write new lines in the copy.` |
| `chart.swing.compound_metre` | note | no | funk 1, 2, 3; industrial 3 (where swing is read) | `line N: <what> has no effect: swing is not played in 6/8, 9/8 or 12/8, and the music it reaches here is in <metres>. Leave it out, or write the music in a metre that swings, such as 3/4 or 4/4.` |
| `chart.velocity.late_at` | note | no | 1, 2 | `line N: pattern '<p>': line(s) <list> have their @ after their first note, so the notes before it play at 100; an @ on an earlier M line (last @<v> on line <L>) lasts only to the end of that line. If they should play at that loudness, put the @ at the start of each of them, for example @<v>.` (the `@` named is the first one on the pattern's last earlier M line with an `@`, FR-006) |
| `chart.velocity.not_carried` | warning | yes | 1, 2 | unchanged from main (lines without `@`) |

Rules versions (one table, `checkRulesVersions()`; FR-013):

| Id | Chart version | Drum row filled (MG-4253) | MG-4187 notes |
|---|---|---|---|
| `mgchart-check/3`, `/4`, `/6` | 1, 2, 3 | no | no |
| `mgchart-check/7`, `/8`, `/9` | 1, 2, 3 | yes | no |
| `mgchart-check/10`, `/11`, `/12` | 1, 2, 3 | no | yes |
| `mgchart-check/13`, `/14`, `/15` | 1, 2, 3 | yes | yes |

A check from now on names `/10` to `/15`. MG-4221, merged with this feature, adds six versions (`/16` to `/21`) that new checks name; `/10`,
`/12` and `/13` in SC-008 then read `/16`, `/18` and `/19`, and the table has eighteen rows. `factory reprove` re-proves a record by its own version (the reading and the notes of
that version) and refuses a record whose `check.rules` this build does not know: `reprove.input_mismatch` "post.json names the
check rules '<id>', which this build does not know". `factory rebuild` reads a song from one reply only for a version that
fills rows; an unknown id is read strictly.

Invariant: for every chart, the MIDI bytes written by `midi-export` are the same as before this feature.
