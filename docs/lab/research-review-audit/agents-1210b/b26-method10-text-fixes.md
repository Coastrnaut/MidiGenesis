# b26: text fixes owed under rulings §36 and its update (method 8 computed, labelled method 10)

Date: 2026-12-10 (EST). Doc-only research agent. Read on research/paper at c21390feb and origin/main at 1c5fcbf2a.
No file was edited except this one. Nothing was built, run or sent.

Each **proposal** (P) gives the file, old text (it occurs exactly once in the file today), new text and the reason.
Each **rulings note** (N) is text for research to add to rulings-2026-12-10.md, used where the file must not be
edited because a deviation entry cites it by sha256.

Counts: **12 proposals** (P1-P12) and **3 rulings notes** (N1-N3), plus one optional blanket note (N4) for other
working notes.

## 0. Recomputation of T1 (from the 2x2 table in t1-report.md)

- Table (tools ok/failed by direct ok/failed): e = 34 (both ok), f = 20 (tools ok, direct failed), g = 1 (tools
  failed, direct ok), h = 5 (both failed). n = 60. p1 (tools) = 54/60 = 0.900; p2 (direct) = 35/60 = 0.583.
- Difference p1 - p2 = 19/60 = 0.316667. Wilson score limits for each share at z = 1.644854 (90%).
- eh - fg = 170 - 20 = 150 > 0. Margin product (e+f)(g+h)(e+g)(f+h) = 54 x 6 x 35 x 25.
- **Method 10** (numerator max(eh - fg - n/2, 0) = 120): phi = 0.225374; interval **0.203371 to 0.422641**, shown as
  **(0.203, 0.423)**.
- **Method 8** (plain phi, numerator 150): phi = 0.281718; interval **0.207473 to 0.419933**. The old text showed
  (0.208, 0.420); 0.208 comes from rounding twice (0.207473 to 0.2075 to 0.208). Rounded once it is (0.207, 0.420).
- Check of the same script against the §36 golden (20,12,2,16) at 95%: method 10 0.056156 to 0.329207; method 8
  0.061805 to 0.324162. Both match §36.
- All values match rulings §36 ruling 3. Verdicts: rule (b) needs a lower limit > -0.10; 0.203 holds. The "whole
  interval above +20 points" reading in t1-report.md:50 still holds (0.203 > 0.20), so that line needs no change.
- Script: `python -I` in the scratchpad, Wilson limits plus Newcombe's delta/epsilon combination. Not kept in the repo.

## 1. Citation check (origin/main 1c5fcbf2a)

| File | Cited by sha in deviations.md / v2/deviation-log.md? | sha in entry = file today? | Action |
|---|---|---|---|
| midi-lane-studies-protocol.md | yes, item 43 (T2): 9c4900dd… at ec5c4bf0a | yes | N1 |
| t1b-protocol.md | yes, item 44 (T1b): d63e947c… at cc00354b1 | yes | N2 |
| rr-replication-protocol.md | yes, item 45 (RR): 26228457… at c255a3fc2 | yes | N3 |
| midi-frozen-vs-optimised-draft.md (protocol O) | no (not yet; O's deviation entry is still owed, O protocol §5 step 4) | file today ef0f687f… | P8 (amendment O7) |
| study400-exploratory-design.md | no | file today 1291b456… | P9-P11 |
| t1-report.md | no | file today d0df4f04… | P1-P3 |

Both deviation files on main were searched for each file name; none of the others is named.

## 2. T1 re-report (task 1)

### P1. t1-report.md:28

- Old:
  `- Paired difference, tools minus direct: **+0.317**, with a 90% paired Newcombe hybrid score interval (method 10) of **(0.208, 0.420)**.`
- New:
  `- Paired difference, tools minus direct: **+0.317**, with a 90% paired Newcombe hybrid score interval (method 10, continuity-corrected phi) of **(0.203, 0.423)**. Method 8 (plain phi), shown as a sensitivity row: (0.207, 0.420).`
- Reason: rulings §36 ruling 3. The first report printed method 8 under the method-10 label.

### P2. t1-report.md:29 (adds a dated correction note after the line)

- Old:
  `- The interval was computed by research's own script, not by a product binary.`
- New:
  ```
  - The interval was computed by research's own script, not by a product binary.
  - **Correction (2026-12-10, rulings §36):** the first version of this report gave "(0.208, 0.420)" as method 10.
    That was method 8 (plain phi, 0.207473 to 0.419933; 0.208 came from rounding twice). Method 10 uses a
    continuity-corrected phi (Newcombe 1998, Stat Med 17:2635-2650, p. 2639): phi 0.225374, interval 0.203371 to
    0.422641. The verdicts do not change. This is a disclosure item.
  ```
- Reason: the report keeps a visible record of the old figure, as the audit files do.

### P3. t1-report.md:44

- Old:
  `- **(b) Not worse** (point estimate >= 0 and 90% lower bound > -0.10): +0.317, lower bound 0.208. **Holds.**`
- New:
  `- **(b) Not worse** (point estimate >= 0 and 90% lower bound > -0.10): +0.317, lower bound 0.203 (method 10; 0.207 by method 8). **Holds.**`
- Reason: same as P1.

### P4. steer13/s2-midi-lane.md (dated note under the existing note on line 2; line 39 is left as sent)

- Old:
  `n> Research note (2026-12-10): written before rulings §27; plan16k now runs at a 75.00 USD per-song bound as batches M6a/M6b (mw7 5af71ffb, mrun7 328b78ed).`
- New:
  ```
  n> Research note (2026-12-10): written before rulings §27; plan16k now runs at a 75.00 USD per-song bound as batches M6a/M6b (mw7 5af71ffb, mrun7 328b78ed).
  > Research note (2026-12-10, rulings §36): T1's interval in section 2, "(0.208, 0.420)", is Newcombe method 8 (plain phi). Method 10 gives (0.203, 0.423). The verdicts do not change.
  ```
- Reason: s2 is a steering input already sent; the file's own convention is a dated note at the top, not a rewrite.
  (The stray "n" at the start of line 2 is left alone; research may fix it in the same edit if wanted.)

### P5. steer13/s5-methods-validity.md (dated note under the opening lines; lines 18-19 left as sent)

- Old:
  `Rulings below are `docs/lab/research-review-audit/rulings-2026-12-10.md` (here "rulings").`
- New:
  ```
  Rulings below are `docs/lab/research-review-audit/rulings-2026-12-10.md` (here "rulings").

  > Research note (2026-12-10, rulings §36): the T1 interval quoted in section 1, "0.208-0.420", is Newcombe method 8 (plain phi). Method 10 gives 0.203-0.423. The verdicts do not change.
  ```
- Reason: as P4.

### N1. Rulings note for midi-lane-studies-protocol.md:39-40 (cited by deviation item 43; must not be edited)

See section 6, N1.

rr-replication-protocol.md:26 restates the old T1 interval; it is covered by N3 (cited by item 45).

## 3. Correction notes for two working notes (task 2)

Both files are research's own dated working notes, not cited by sha in any deviation entry. Their own convention is a
dated note that quotes the old text, so the proposals append notes and leave the original lines as written.

### P6. rev-redteam-fix-log-b.md (append at the end; corrects line 29)

- Old (last line of the file):
  `- rev16 open item 1 ("diagnostic P019") and the other rev16 content not named by the red team are unchanged.`
- New:
  ```
  - rev16 open item 1 ("diagnostic P019") and the other rev16 content not named by the red team are unchanged.

  ## Correction (2026-12-10, rulings §36 and its update)

  - Finding 1 (line 29) says `pairedRiskDifference` computes `newcombe_paired_score` "with the phi correction". That is
    wrong. At 74acb434b, src/analysis/experiment_stats_proportion.cpp line 234 sets
    `phi = (a * d - b * c) / sqrt(den)`: a plain phi with no continuity correction. That is Newcombe's method 8. The
    code calls it method 10, which uses the corrected numerator max(ad - bc - n/2, 0) when ad > bc (Newcombe 1998,
    p. 2639). The rest of finding 1 stands: a paired Newcombe function is in the product, but it is method 8. The
    method-10 function is MG-1129 (post-run sweep).
  ```
- Reason: §36 update names this line ("the phi correction" is wrong). Line 234 = line 15 of the 220-243 range, read
  with `git show 74acb434b:src/analysis/experiment_stats_proportion.cpp`.

### P7. r8-oracle-protocol-review-2.md (append at the end; corrects lines 15 and 97)

- Old (last line of the file):
  `- **Still open:** S3 (published anchors; research supplies them before the study). The other items are closed.`
- New:
  ```
  - **Still open:** S3 (published anchors; research supplies them before the study). The other items are closed.

  ## 7. Correction (2026-12-10, rulings §36 and its update)

  - Line 15 calls the oracle's `newcombe_paired_score` "Newcombe 1998 method 10". Line 97 says the product's
    `pairedRiskDifference` is "covered by `newcombe_paired_score`". Both readings are wrong for method 10.
  - At 90fe769c0 and at 6000b4aa0, tests/oracles/stats_methods/proportion.cpp (about lines 145-176) computes phi as
    `(a d - b c) / sqrt(product)`, a plain phi. That is Newcombe's method 8. The product function uses the same plain
    phi. So the oracle agrees with the product by repeating the same mislabel. It is not an independent check of
    method 10, and its goldens (newcombe_paired_score.json) hold method-8 values.
  - This is the risk the S3 note in section 1 (item 2) named: a misremembered formula matched a golden worked by the
    same author. S3 therefore stays open, and the oracle's goldens must be replaced with the §36 goldens:
    (20,12,2,16), (35,14,0,1), (1,98,0,1), (27,0,0,27), margin-zero (54,0,0,0) and (0,30,0,0), negative phi (2,97,1,0).
  - S1's Newcombe part is reopened: "partly fixed" holds for method 8 only. S5's closure stands for the declaration
    scan, but the Newcombe coverage row reads "covered for method 8; method 10 not in the oracle until MG-1129".
  - The 400 USD study's oracle row stays blocked until the oracle is fixed (§36 update).
  ```
- Reason: §36 update names lines 15 and 97. The plain phi was re-read at both revisions with `git show`.

## 4. Post-RC1 protocols that name "method 10" (task 3)

### N2, N3. t1b-protocol.md and rr-replication-protocol.md

Both are cited by sha in deviation items 44 and 45 on main, and the cited sha equals the file today. They are not
edited. See section 6.

### P8. midi-frozen-vs-optimised-draft.md (protocol O): amendment O7, appended

Protocol O is not yet cited by any deviation entry (its entry is owed by §5 step 4, after research's pinning
amendment). It is amended by appended, dated amendments (O1-O6), so the fix is an amendment O7, not a rewrite of
lines 30 and 79. **Condition:** O7 must land before the protocol sha is pinned in O's deviation entry. If the entry
already cites the sha when research applies this, use a rulings note in the form of N2 instead.

- Old (last line of the file):
  `   way it is not RC1, not confirmatory, and the 400 USD study uses fresh briefs and seeds.`
- New:
  ```
     way it is not RC1, not confirmatory, and the 400 USD study uses fresh briefs and seeds.

  **O7 (2026-12-10, research, before any O send): which Newcombe method (rulings §36).** "Method 10" in §2, §5 and O5
  item 3 means Newcombe's (1998, Stat Med 17:2635-2650, p. 2639) method 10: Wilson score limits without continuity
  correction, combined through a phi whose numerator is max(eh - fg - n/2, 0) when eh > fg (eh - fg otherwise; phi 0
  when a margin product is 0). Method 8 (plain phi) is shown beside it as a sensitivity row. This applies to the F vs O
  primary and to the O vs O-min contrast. The product's `paired_risk_difference` and `studio stats proportion` paired
  compute method 8 under a method-10 label and are not used for these intervals. Research computes both intervals with
  its own script and checks it first against the §36 goldens, including (20,12,2,16) at 95%: method 10 0.056156 to
  0.329207, method 8 0.061805 to 0.324162. No other part of the protocol changes.
  ```
- Reason: §36 ruling 2 (O uses true method 10, method 8 beside it). "As published" in lines 30 and 79 already means
  the paper's method; O7 removes the doubt created by the code's label.

### P9. study400-exploratory-design.md:92-93

- Old:
  `   for paired proportions (Newcombe 1998, method 10, no continuity correction). It behaves well at every n in`
- New:
  `   for paired proportions (Newcombe 1998, method 10: Wilson limits without continuity correction, combined through the continuity-corrected phi; method 8, with plain phi, shown beside it as a sensitivity row; rulings §36). It behaves well at every n in`
- Reason: "no continuity correction" is ambiguous (a8 N1): method 10 corrects phi, not the limits. §36 ruling 2.
  The file is a design for the owner, not registered and not cited by any deviation entry.

### P10. study400-exploratory-design.md:684-685

- Old:
  `method 10, no continuity correction); BCa bootstrap`
- New:
  `method 10, continuity-corrected phi, with method 8 as a sensitivity row; rulings §36); BCa bootstrap`
- Reason: as P9. This is the hand-off text to engineering; it must name the corrected phi so the oracle and product
  goldens are the §36 ones.

### P11. study400-exploratory-design.md change log (append)

- Old (last line of the file):
  `      question. Old: no instruction for the CS-1 question.`
- New:
  ```
        question. Old: no instruction for the CS-1 question.
  - 2026-12-10 (research, rulings §36): sections 1.2 (item 1) and 8.1 (item 4) now say Newcombe method 10 uses the
    continuity-corrected phi, with method 8 as a sensitivity row. Old: "method 10, no continuity correction" (twice).
  ```
- Reason: the file records every change with the old text.

## 5. Disclosure register item (task 4)

### P12. agents-1210b/b8-disclosure-addendum-merged.md: item 35 after item 34

Adapted from b18 section 8, with the §36 values. Part B's heading should then read "(items 25-35)".

- Old:
  `    - **Status:** open until research records the T0/T2 choice.`
- New:
  ```
      - **Status:** open until research records the T0/T2 choice.

  35. **Paired Newcombe interval: method 8 computed, labelled method 10; T1 re-reported.**
      - **What happened:** the package function `paired_risk_difference` (scripts/experiments/stats.py:558-578) and its
        C++ port `pairedRiskDifference` (src/analysis/experiment_stats_proportion.cpp:220-242) at the frozen build
        3190b5597 compute Newcombe's (1998, Stat Med 17:2635-2650) method 8, the hybrid score interval with a plain phi.
        The code and its README call it method 10, which uses a continuity-corrected phi. No registered RC1 analysis
        uses this function: the package marks it not validated and refuses any entry that names it, and the
        paired-binary entries (E10, E29, E32, E50, E52) use exact McNemar. No RP-031 stage or R-1..R-6 block calls it.
        The MIDI lane study T1 (exploratory, not evidence) registered method 10, but research's own script computed
        it with the plain phi. T1's first report gave (0.208, 0.420); that was method 8 (0.207473 to 0.419933).
      - **When:** T1 reported 2026-12-10 08:29 EST (2d3384181); mislabel found and settled 2026-12-10 (rulings §36,
        agents-1210b/b11 and b18).
      - **Effect on evidence:** none on RC1. T1 is re-reported with method 10 at 90%: (0.203, 0.423) (phi 0.225374,
        0.203371 to 0.422641), method 8 beside it. T1's verdicts do not change: the lower limit stays above 0 and
        above -0.10. Paper v1's post hoc Newcombe intervals (posthoc_genre.py) are true method 10 and are not affected.
      - **Ruling:** rulings §36 rulings 1-4 and the §36 update. The frozen function and its pinned outputs are left
        unchanged. After the runs it is relabelled method 8 and a separate method-10 function with the §36 goldens is
        added (MG-1129). Every post-RC1 analysis (T1b, RR, O and the 400 USD study) uses method 10 with method 8 as a
        sensitivity row. The Round 8 stats oracle had the same mislabel and is corrected before it is used as a check.
      - **Status:** T1 re-report owed (b26 P1-P3); MG-1129 open.
  ```
- Reason: §36 ruling 3 makes the T1 change a disclosure item.

## 6. Rulings notes (to add to rulings-2026-12-10.md, for example as a new section 40)

```
## 40. §36 follow-through: "method 10" in cited protocols (agents-1210b/b26)

- **N1. midi-lane-studies-protocol.md:39-40** (cited by deviation item 43 at sha256 9c4900dd…, research/paper
  ec5c4bf0a; not edited). Its "paired Newcombe hybrid score method (Newcombe 1998, method 10)" is read as true method
  10, the continuity-corrected phi of §36. T1's first report computed method 8 under that name; T1 is re-reported per
  §36 ruling 3 (method 10 (0.203, 0.423); method 8 (0.207, 0.420)). T2 used a percentile bootstrap and is not
  affected.
- **N2. t1b-protocol.md:58 and :86** (cited by deviation item 44 at sha256 d63e947c…, research/paper cc00354b1; not
  edited). "Method 10" there means true method 10 per §36 ruling 2, with method 8 shown beside it as a sensitivity row.
  Line 86's "computed by research's script, as in T1" means the same kind of script, not T1's formula: the T1b
  interval uses the corrected phi, and the script is checked first against the §36 goldens. The decision rule (b)
  (90% lower bound > -0.05) is read on the method-10 interval.
- **N3. rr-replication-protocol.md:26 and :63** (cited by deviation item 45 at sha256 26228457…, research/paper
  c255a3fc2; not edited). Line 26's T1 interval "0.208 to 0.420" is method 8; T1's method-10 interval is 0.203 to
  0.423 (§36 ruling 3). Line 63's "same estimand, method and fields as T1 ... (method 10)" means true method 10 with
  the corrected phi, method 8 beside it; the registered estimand, pairs and fields are unchanged. The RR-1 replication
  criterion (90% lower bound > 0) and the pooled T1 + RR-1 estimate are read on method 10.
```

### N4 (optional blanket note, same section)

```
- **N4. Other working notes** that say "method 10, no continuity correction" or "method 10" without the phi
  (study400-readiness.md:83, rev14-new-study-protocol-draft.md:445, rev10-fidelity-and-oracles.md:390 and :451,
  r8-oracle-coverage-ruling.md:54, r8-oracle-protocol-review.md:32, rev-tonight-redteam.md:162-163,
  study400-exploratory-design-redteam.md:19, :38 and :285, steer13/s3-optimised-build-O.md:20,
  tool-use-pilot-feasibility.md:33, agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md:32) are read as true method 10
  per §36. They are dated working notes and are not rewritten. b4 line 32's plain phi is superseded by §36.
```

## 7. Not proposed here

- scripts/experiments/README.md:153, stats.py:562, `tost_paired_proportions` (stats.py:784-790), `studio stats
  proportion` paired (studio_stats.cpp:344) and the Round 8 oracle files: engineering items under MG-1129. Research does
  not edit them.
- docs/lab/paper/deviations.md and v2/deviation-log.md: no change. Item 11 (paper v1 post hoc) is true method 10.
- t1-report.md:50 and :72: no change needed (50 still holds; 72 is T1b's rule text with no method number).
