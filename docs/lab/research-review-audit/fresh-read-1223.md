# Fresh read of both papers (group R99, 2026-12-23)

Papers as on `origin/research/paper` at `c401a7ae1`: `manuscript.md` (2,480 lines) and `technical-report.md`
(3,150 lines). Nothing in the papers is edited here; changes are proposed as pairs.

## Plan (committed before any result)

1. Read both papers from the first to the last line. Note contradictions, claims above their result, metric comparisons
   without the E64 limit, and sentences that cannot be followed.
2. A script (`fresh-read-1223/numbers.py`) collects every number with its unit or noun and the entry id near it, in both
   papers, and lists the keys that carry more than one value. Every listed key is judged by reading, not by the script.
3. The 39 metrics marked by E64 are taken from the record. Each mention in the papers is classed: carries the limit, is
   not touched by the mark (with the reason), or lacks the limit.
4. The 20 hardest sentences get a shorter version of the same meaning.
5. Method check: three contradictions are planted in a scratch copy, two in numbers and one in words. The number script
   must list the numbers; what it cannot find is stated.
6. Pairs are ranked (false or contradictory, too strong, unclear), tried on scratch copies with equal line counts and
   `check_tables.py`.

Not done here: no run of any experiment, no build, no provider call, E43 and E63 untouched. Sentences under
"Consequences fixed before the runs" are listed only. Stop at 10:45 EST.
