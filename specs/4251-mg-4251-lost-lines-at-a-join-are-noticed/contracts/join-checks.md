# Contract: the join checks, version 1

Asked once for each song that was joined from several answers, after the bar rule and after the text was read as a chart without an error.

**The part at the cut**: every `PAT` in which the last character before a cut or the first one after it stands.

| Check | Looks at | Sign when |
|---|---|---|
| `part_length` | each part at the cut without `BARS`, own metre or unit, not copied and not copied from | its bars aren't 1, 2, 4, 8, 12, 16, 24 or 32, it has a plain place, and no plain place is a whole multiple of its bars |
| `unplaced_part` | every part that isn't at the cut | no section and no other part uses it |
| `drum_rows` | the drum rows of each part at the cut, between two `BAR` lines | two rows have different numbers of steps (without `|` and spaces); rows with `(` are left out |
| `empty_bar` | each `BAR` line of each part at the cut | only blank lines and comments until the next `BAR` line or the end of the part, and the next one isn't the same number |
| `line_twice` | each part at the cut, and the two lines at the cut | two equal `N` lines follow each other; or one drum has two rows between two `BAR` lines; or the two lines at a cut are equal. Never for `M`, `G`, `S`, `A` and `BAR` |

A plain place has no `once`, `loop`, `from=` or `skip=`. Each check gives at most one sign for each part: its first place, with the number of others.

Words: "no sign of a lost line was found" for an empty list. Never "complete".

`factory plan`, `factory ask` and `factory consent` print for an arm with the setting:
"join checks that hold a song: part_length, …".

Warning at import, post and in the studio: "join check NAME, line N of joined.txt, WHO: SENTENCE", WHO as in the other warnings about a join ("not yet accepted by a person", "accepted by the BAR rule, …", "accepted by
NAME").

`factory accept-join` without `--author` prints "held: " and the note before the cuts, for a song that a check holds.
