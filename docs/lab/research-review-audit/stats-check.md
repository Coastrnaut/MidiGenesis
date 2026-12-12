# Statistics check (RP-310, RP-418, RP-751)

2026-12-12, doc-only. Papers read: `manuscript.md` and `technical-report.md` at f9a8f88cc. Results read:
`MidiGenesis-out` at 2dcf0545b. No frozen file, manuscript or report was changed.

| Item | Verdict | Where |
|---|---|---|
| RP-310, method 10 against a published table | Passes, with one part open | `stats-check-method10.py` |
| RP-418, cautions applied to every comparison | Applied to 45 rows. 20 rows have at least one caution not met | `stats-cautions.tsv` |
| RP-751, each method validated or marked | Done for the 25 run entries. One test was not computed and is not validated. One owner rule is still owed | `stats-methods.tsv` |

Most results hold. `stats-check-recompute.py` gives the stored p value for E02, E03, E05, E06, E08, E10, E47 and E50.
**No outcome changes.** Two printed intervals should change.

## Changes to a reported value or claim

**1. E50: the interval belongs to another mean, and the p value rests on a poor test.**

- The paper prints 0.036 [0.0, 0.107]. 0.036 is the mean over 83 error codes. The interval was drawn around the mean
  over 1,308 items, which is 0.047. For the mean over codes the interval is [0.0, 0.084].
- The second E50 line, fix against hint, has the same fault: 0.013 [0.0, 0.063] should be 0.013 [0.0, 0.038].
- The t test used 83 differences: 80 are zero and 3 are one. The sign test, which the registration named as the
  fallback, gives 0.125. The fallback was not triggered, so 0.0416 stays the registered value.

Proposed for the E50 row: "0.036 [0.0, 0.084], mean over 83 codes (the run's own interval, [0.0, 0.107], is for the
mean over items, 0.047)". Proposed after "repaired three kinds of unknown-name error that the location alone did
not": "The registered t test gives p 0.0416. An exact sign test on the three codes that changed gives 0.125, so the
p value depends on the test." Proposed for the other line: "0.013 [0.0, 0.038], raw p 0.15, exact sign test 0.25".

**2. E04: the false-positive intervals are too narrow.** They treat 166 and 168 comparisons as independent, but each
song appears in about seven. The entry's own AUC interval keeps songs together, and these should too.

| Songs without a copy | Printed | Songs kept together |
|---|---|---|
| Unrelated songs, 102 of 166 | 0.61 [0.54, 0.69] | 0.61 [0.52, 0.71] |
| Engine-made songs, 146 of 168 | 0.87 [0.81, 0.91] | 0.87 [0.77, 0.95] |

Proposed: print the right-hand column and add "(songs resampled whole)". If the comparison songs are kept together
instead, the first interval is [0.49, 0.74]. The claim stays: the finder flags most songs without a copy.

**3. RP-031 and the supplement: order of the arms.** Request times in the stored logs show that in each block arm C
ran after arms A, B and D. All cells of C2, then var-A, ran last. Limit 4 in manuscript Section 8 names this fault for
R-2 only. Proposed there: "In RP-031 arm C ran after arms A, B and D in every block, and the repeat samples C2 and
var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium cells. A change at the provider over
those hours cannot be told apart from a difference between arms." It must stand beside any arm comparison in Slot G.

**4. E17: half the songs could not show a difference.** In 12 of 24 songs no section end has a definable cadence, and
the rule counts these as 0. Proposed for the caveat: "In 12 of 24 songs no section end had a cadence that could be
judged; these count as 0 in both arms."

**5. E10: the test could not reach 0.05.** Proposed after "only 3 with a difference": "so the smallest possible p is
0.125". It is a result without information, not evidence of no effect.

**6. E04's p value of 0.0.** It is a limit, as the paper says. Optional addition: "an exact sign test gives 6.0e-8".

**7. E03: how undefined songs were counted.** For swing, two songs had no rank correlation. They entered the test as 0,
which gives the printed 0.00057. Without them p is 2.4e-7. Proposed: "the two undefined songs count as 0".

## Rules that need one sentence

- **Adjustment of secondary results.** `experiments-r6.md` says Holm within the entry. The frozen registry says
  Benjamini-Hochberg, and the paper follows the registry. I found no deviation entry for this. Proposed: "The
  registration text names Holm for secondary results and the frozen registry names Benjamini-Hochberg; the registry
  was followed."
- **Bootstrap intervals.** Coverage was checked for means only. Proposed for the methods section: "Bootstrap
  intervals of shifts, medians, AUC and ICC use the same code, but their coverage was not checked."
- **E59.** The 72 control items are 24 lengths at 3 seeds, drawn as if independent. The stored files lack the scores
  per item, so I could not recompute. Only the random-notes interval can change; the outcome cannot.
- **Mid-p.** No McNemar p has a mid-p value beside it. For the genre comparison in X2: exact 7.6e-6, mid-p 3.8e-6.
- **X2 genre.** The p value is marked post hoc. Add "unadjusted".

## RP-310 in detail

Method 10 is Newcombe's 1998 interval for the difference of two paired shares, with a corrected correlation term. The
script uses only the textbook formula. It is compared with Table III of that paper.

- 35 of 36 limits agree within 0.00005. The other is the lower limit for counts (1, 97, 1, 1): printed 0.8736,
  computed 0.87367. Methods 8 and 10 are equal there, so this is a slip in the table or in our copy.
- Without the correction only 7 of 18 rows fit, so the check can tell method 8 from method 10.
- The expected values committed with the product fix (MG-1129) agree to 25 decimals.
- Both X2 intervals in the papers are method 10 and are right.
- **Open:** the table was copied from the paper by an earlier research session. No PDF of the paper is held, so I could
  not check the copy. This is task T012 of `rp208-method10-table3-check.md`.

## RP-751 in detail

- **Not computed, not validated:** the test of E59's AUC against 0.5. Only the paired form of that test is validated.
- **Own tests only:** the share of variants with the same sign (E39).
- **Published example:** five methods that the 25 entries used or that adjust them have one: the t test, Wilson, ICC,
  Benjamini-Hochberg and Newcombe. The others rest on independent enumeration.
- **Row classes:** Methods, limitations and reading guide use one map. A row refused before sending is class 4; a row
  cut after sending is class 6.
- **Failed cells counted as 0:** the rule has one home, `rc1-operational-rules.md` §7; the other sections point to it.
- **E52:** ten clusters where twelve are needed. Count clusters at registration. The tritone case named in the
  registration was never built.
- **Owed by the owner:** how to count a plan request that the model declines. Research recommends a failure of the
  assigned arm with no repair turn. No registered entry needs the rule; a later paid study does.

## RP-418 in detail

- **Adjustment:** traced for all 17 registered contrasts. The frozen claim table has still to agree.
- **Order:** offline entries are fixed programs, so order cannot matter. Only the paid lines and X8 are at risk.
- **False-alarm check:** missing in 12 rows. It matters most for E50, E02 and X6.
- **Rater agreement:** no comparison uses raters. The check of failure classes by two coders was not done, so no class
  in the papers has an agreement figure. If the owner listens, one listener gives no agreement figure either.
- **Study 400 plan, line 217:** it says the disagreement between two samples of one arm is the least that any contrast
  can show. That is not so. Two samples of an arm that passes 60% of the time disagree in 48% of briefs; against an
  arm that passes 90%, the figure is 42%. Proposed: "a guide to the noise, not a lower limit".

## Not checked

XC-13 and Slot K results (empty), method 10's table against the paper itself, E59's and E09's intervals, Spearman,
Kendall, TOST and ICC values from stored results, the p values of the earlier -0.152 study, and the two sealed entries
(not run).
