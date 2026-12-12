# Rules: study size, missing data, intervals and null results (RP-413; also RP-346, RP-369, RP-426)

Applies to every later study that compares two or more arms or tests a metric. Rules 1 to 7 are met before the study is
sealed, that is, before any result can be seen.

1. Name one main outcome, its unit and the smallest number of units the method supports. Check that the planned number
   reaches it.
   Why: one entry had too few clusters, and only the guard inside the run caught it. From: i42819, c477.
2. State the smallest effect the study can detect at the planned size, with the power and the error rate used.
   Why: without it, a reader cannot tell "no effect" from "too small to see". From: i41107.
3. Commit the script that computes the power and any planned interval width. Give its path, commit and sha256 beside the
   number. A number with no script is removed.
   Why: one set of projected widths had no calculation that could be found. From: i10848, i42413.
4. Fix how missing units count. Report the main result, then the two extremes: all missing units as failures, and all as
   successes. Keep observed, missing, refused and not-yet-run units apart.
   Why: the choice can change the result, so it may not be made after seeing it. From: i7235, CX016-0303.
5. If "no difference" may be claimed, fix the margin below which a difference does not matter, with its reason.
   From: i21529.
6. Run every arm once from start to end on practice inputs, and check that the arms really differ on the build used.
   Why: two arms of one registered study were the same by construction. From: i7347.
7. For a paid comparison, also:
   - run all arms of one brief close together, in mixed order, not one arm after another. Why: a change at the provider or
     an early stop would fall on one arm. From: RP-346, i43622.
   - use briefs that were not used to tune the prompts, and include the local model as its own group. From: i43623.
   - count a refusal only when the provider reports one; never tell the model how much time or money is left; a request
     still open at the deadline is a deadline stop. From: RP-426, i42611, i42612.
   - wait for the rate limit before sending; a rate-limit answer to a sent request stops that song, with no second send
     and no change of key. From: i42615.
   - check that no reference song is in the prompts or the starting state. From: i42705.
   - give each safeguard a planted bad case that it must catch before the first paid request. From: RP-426.
8. Give every comparison an interval. For a statement about new pieces, give a prediction interval as well.
   From: i21529.
9. Word the result by this table. From: c382, i21529.

   | Interval | Words to use |
   |---|---|
   | leaves out zero | "differs", with the size and the interval |
   | includes zero, and no margin was fixed | "inconclusive"; never "no effect" or "the same" |
   | lies fully inside the fixed margin | "no difference larger than the margin" |
   | includes zero and passes the margin | "inconclusive" |

10. Report every negative result with its settings, its number of runs and the size of effect it rules out.
    From: i21908.
11. A main outcome, margin or minimum changed after a result was seen makes the analysis exploratory. Say so beside the
    number. From: RP-369, c468.
12. One personal listening session is not evidence about what listeners hear. From: CX016-0303.

## Checklist items

- Are the main outcome, unit, planned size, smallest supported size and smallest detectable effect stated?
- Is the power script committed, with its sha256 beside the number?
- Are the missing-data rule and both extremes written down?
- Is a margin fixed, or is "no difference" ruled out as a conclusion?
- Did every arm run once on practice inputs, and do the arms differ?
- Paid study: mixed order, new briefs, local model group, planted cases for each safeguard?
- In the report: an interval for every comparison, and the words of rule 9?
