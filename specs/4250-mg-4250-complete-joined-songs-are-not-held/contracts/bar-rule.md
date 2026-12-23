# Contract: the bar rule, version 3

For every `BAR n` line at a cut, inside a pattern that has a last `BAR` number L (0 when none) and W bars written before the line:

| Order | Condition | Result |
|---|---|---|
| 1 | n = L, nothing on either line or between them but comments and blank lines, and it isn't the third one | see "twice" below |
| 2 | n ≤ L | held: "BAR n of PAT p (line k) repeats a bar or goes back" |
| 3 | the pattern is no copy, and n > max(L, W) + 1 | held: "a bar may be missing at the seam before BAR n of PAT p (line k)" |

Twice: the bars before the first of the two must be exactly n - 1 (not asked for a copy), else held: "BAR n of PAT p (line k) stands twice at the
seam, after B bars". Then every later `BAR` line of the pattern is judged as if it stood at the cut, and at its end the pattern's bars T must equal
the number after `BARS`, or, without `BARS`, fill every plain place (no `once`, `loop`, `from=`, `skip=`) evenly, with at least one such place. Else held:
"BAR n of PAT p stands twice at the seam and the part has T bars, not M as BARS says" or "..., which its places don't confirm".

A cut on or right after the `PAT` line is a cut of that pattern: L and W are 0 there, its first `BAR` line is judged with the table above and its end with the
next rule (version 3; in version 2 such a cut was forgotten and a lost bar 1 was taken). A cut before the
`PAT` line is no cut of that pattern: a line lost there stood before it, and the new pattern may begin at any bar. When the next text writes the last
lines before the cut again, every one of these lines counts as a line at the cut, so a `PAT` line among them is a cut of its pattern. Lines are
compared letter by letter, upper and lower case included.

For a pattern with a cut that is no copy, when it ends: held when max(L, W) is smaller than the number after `BARS`: "the last bar of PAT p may be
missing at the seam before line k".

A note about the whole joined song begins with "bar rule 3: ". A cut inside a line that has no clean reading keeps today's note, with the reason
of each reading in brackets; the reason of the bar rule begins with the same words there.

Words in `factory accept-join`, `factory post` and the studio for a join that the rule took: "accepted by the BAR rule, version 3, not by a person" (the number in the record).
Without a version in the record: "accepted by the BAR rule, not by a person", as before.

Readers that name the number in the record, and nothing when there is none: `factory status` (`  (seam judged by the BAR rule, version N)` at the end of the song's
line; `--json`: `bar_rule_version` of the cell, also after a person accepted the song), the warnings above, and `factory reprove` (`bar_rule_version` of a
song's result, read from the warnings in the filed song's record, so only for a song that the rule took and no person accepted).

What the rule can't see: the notes of a bar are lost and its `BAR` line stands; the last bars of a pattern without a `BARS` line are lost.

The line with the finished songs: `completion: delivered D of N (P%); target T% attended|unattended: met|below`, as before. When J of the D songs were joined
from several replies and no person has accepted them, it goes on with `; J of them were joined from several replies and not yet accepted by a person` (with
J = 1: `was` for `were`). `factory status --json` has J as `completion.joined_not_accepted`, also when it is 0.
