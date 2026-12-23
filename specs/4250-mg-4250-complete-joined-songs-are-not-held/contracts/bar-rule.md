# Contract: the bar rule, version 2

For every `BAR n` line at a cut, inside a pattern that has a last `BAR` number L (0 when none) and W bars written before the line:

| Order | Condition | Result |
|---|---|---|
| 1 | n = L and nothing but blank lines and comments since `BAR L` | nothing is wrong |
| 2 | n ≤ L | held: "BAR n of PAT p (line k) repeats a bar or goes back" |
| 3 | the pattern is no copy, and n > max(L, W) + 1 | held: "a bar may be missing at the seam before BAR n of PAT p (line k)" |

For a pattern with a cut that is no copy, when it ends: held when max(L, W) is smaller than the number after `BARS`: "the last bar of PAT p may be
missing at the seam before line k".

A note about the whole joined song begins with "bar rule 2: ". A cut inside a line that has no clean reading keeps today's note, with the reason
of each reading in brackets; the reason of the bar rule begins with the same words there.

Words in `factory accept-join`, `factory post` and the studio for a join that the rule took: "accepted by the BAR rule, version 2, not by a person".
Without a version in the record: "accepted by the BAR rule, not by a person", as before.
