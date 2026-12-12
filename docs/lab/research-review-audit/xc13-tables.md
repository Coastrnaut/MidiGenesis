# XC-13: RP-031 tables from stored outputs, supplement blocks and open definitions

Research, 2026-12-12 EST. Exploratory (owner, 2026-12-09). The RP-031 tables are filled in
[../paper/v2/rp031-report-v2.md](../paper/v2/rp031-report-v2.md), the skeleton re-pinned by
[rp-031/fill-record-deviation-003.md](rp-031/fill-record-deviation-003.md). This file holds what that report has no slot
for: the waiting list, the check of the statistics, the supplement blocks and the definitions that disagree.

Every count of plans below is a technical outcome: the route accepted the plan or refused it. It says nothing about
musical quality.

## 1. What is filled and what waits

| Step | State |
|---|---|
| 1 spend, 2 custody, 3 provenance | done by XC-08, XC-10 and XC-07. Here, 365 wire-log and result.json hashes were recomputed against xc07-provenance.tsv: 365 equal |
| 4 attempt ledger | filled: 73 attempts, 1,878 requests, 71.075888 USD |
| 5 cell map | done in `xc13_tables.py`; each bench cell is joined to its requests, checked against token sums and the checkpoint keys (581 requests, same order) |
| 6 arm D ranking | waiting for the lead's XC-13 offline run. 23 briefs have at least one plan to rank; 7 have none and are failed cells |
| 7 arm R | waiting for the lead's XC-13 offline run; context only (rulings §177) |
| 8 plan checks and realisation at seeds 1-5 | waiting. The route's own accept or refuse is given as "recorded" |
| 9 adherence, 12 comparisons, 13 Holm, 14-15 adherence rows | waiting. No adherence value exists, so none was computed |
| 10 T1, 16 cost | T1 filled. Section 7 of the report is filled on another branch |

Failed cells stay in the denominator. Recorded failures, of 30 briefs per arm: A 17, B 30, C 2, D 7, C2 4; variance block
46 of 90. No cell is uncertain, not started or stopped, and no registered cell was refused by the provider.

## 2. The three registered comparisons

They belong to one Holm family with m = 3, reported as exploratory. All three still have no estimate, interval or p.

| Comparison | pairs | both have a plan | only C | only the other arm | neither | difference in share with a plan |
|---|---|---|---|---|---|---|
| C vs A | 30 | 11 | 17 | 2 | 0 | +0.500 |
| C vs B | 30 | 0 | 28 | 0 | 2 | +0.933 |
| C vs D (any of 10 plans) | 30 | 22 | 6 | 1 | 1 | +0.167 |

These counts have no interval and no p on purpose: validity is registered as descriptive (protocol lines 50-53, supplement
line 32). The registered test is on adherence.

What the failures alone already fix under intention to treat:
- Arms A and B have an adherence median of 0, because more than half of their cells failed.
- In C vs B every difference equals C's own value, because all 30 arm B cells are 0. If k of C's 28 cells have adherence
  above 0, the raw p is 0.5 to the power k, and it cannot be below 3.7e-09. That result will show that arm B failed at its
  registered tool limit. It will not show that tools in general do worse.
- The per-protocol row for C vs B has no pairs (rulings §20.7).

## 3. Check of the statistics code

The registered results must come from the frozen `studio stats`. `scripts/experiments/stats.py` is its checked twin, and
is ready as a cross-check. `python -I xc13_tables.py --check` runs these cases. The current file and the frozen one
(sha256 b037dabb...) gave identical results on both samples.

1. **Wilcoxon, one-sided, exact.** Differences 0, 1/3, 1/3, -1/3, 2/3, 1. The zero is dropped. The three values of size
   1/3 share rank 2, then come ranks 4 and 5. W+ = 2 + 2 + 4 + 5 = 13 of 15. Of the 32 sign patterns, four reach 13 or more
   (no negative, or exactly one of the rank 2 values negative), so p = 4/32 = 0.125. Code: 0.125.
2. **Hodges-Lehmann shift.** Differences 1, 2, 6. Pair averages 1, 1.5, 2, 3.5, 4, 6; median 2.75. Code: 2.75.
3. **Percentile bootstrap interval, 95%.** Same three values. The resample 1, 1, 1 has chance 1/27 = 3.7%, above the 2.5%
   tail, and so has 6, 6, 6. So the interval is 1 to 6. Code (10,000 resamples, seed 20261203): 1 to 6.
4. **Holm, m = 3.** Raw p 0.01, 0.04, 0.03 become 0.03, 0.06 (0.04 is raised to the step before it) and 0.06. Code: same.

## 4. Supplement blocks R-1 to R-6 (descriptive only)

These blocks are outside the registered family. They have no test and are never pooled with RP-031. Adherence for every
block waits for realisation, which the supplement protocol also asks for (rc1-supplement-spend-plan.md lines 81-86).

| Block | cells | with a plan | failed | USD per cell, median | range | calls median | wall time s median | top failure codes |
|---|---|---|---|---|---|---|---|---|
| R-1, arm B samples 2-4 | 90 | 0 | 89, plus 1 provider refusal (P022 sample 2) | 0.0956 | 0.0499 to 0.1742 | 2 | 15 | tool.loop_limit 89 |
| R-2, arm A low effort | 30 | 6 | 24 | 0.0852 | 0.0359 to 0.1163 | 2 | 17 | mgl.arr.unknown_instrument 9, mgl.sem.unknown_reference 7, mgl.sem.unknown_param 3 |
| R-2, arm A high effort | 30 | 17 | 13 | 0.1403 | 0.0610 to 0.2608 | 2 | 42 | mgl.sem.unknown_reference 10, three codes once each |
| R-3, arm C sample 3 | 30 | 29 | 1 | 0.5848 | 0.1553 to 0.7494 | 24 | 94 | mgl.arr.unknown_instrument 1 |
| R-4, arm C low effort | 30 | 19 | 11 | 0.3875 | 0.0978 to 0.4843 | 20 | 72 | mgl.arr.unknown_instrument 7, mgl.parse.unexpected_token 4 |
| R-4, arm C high effort | 30 | 30 | 0 | 0.6463 | 0.5304 to 0.8128 | 23 | 106 | none |
| R-5, arm D second draw, per brief | 30 | 20 | 10 | 0.6712 | 0.4042 to 1.1461 | 10 | 207 | 257 of 300 plans failed: mgl.parse.unexpected_token 147, mgl.sem.unknown_reference 63, mgl.arr.unknown_instrument 16 |
| R-6, arm C sample 4, P001-P015 | 15 | 14 | 1 | 0.5786 | 0.1309 to 0.6795 | 24 | 93 | mgl.parse.unexpected_token 1 |

The eight rows sum to 88.974656 USD, as in XC-08. Of this, 0.209640 USD is booked, not billed: R-1 P022 sample 2
(0.188600) and one request of R-3 P010 (0.021040). The R-1 cost median leaves P022 sample 2 out because it never reached the
model; the R-3 P010 cell includes its booked amount. R-3 P010 has an accepted plan, so it counts as a plan (rulings §20.6)
and as one route failure (§65).

Same brief, accepted plan or not, against the medium-effort or first sample. The low and high effort cells ran later than
the medium ones, so effort is mixed with time.

| Block vs RP-031 | pairs | both | only the block | only RP-031 | neither | difference |
|---|---|---|---|---|---|---|
| A low vs A | 30 | 5 | 1 | 8 | 16 | -0.233 |
| A high vs A | 30 | 9 | 8 | 4 | 9 | +0.133 |
| C low vs C | 30 | 18 | 1 | 10 | 1 | -0.300 |
| C high vs C | 30 | 28 | 2 | 0 | 0 | +0.067 |
| C sample 3 vs C | 30 | 27 | 2 | 1 | 0 | +0.033 |
| C sample 4 vs C | 15 | 13 | 1 | 1 | 0 | 0.000 |
| D second draw vs D | 30 | 16 | 4 | 7 | 3 | -0.100 |

## 5. Definitions that disagree

Line numbers: "protocol" is rp031-protocol.md, "supplement" is paid-supplement-draft.md, "commands" is
rp031-stage1-commands.md (all in ../paper/v2/), "rulings" is rulings-2026-12-10.md, and "report" is the filled
rp031-report-v2.md. No value is chosen here.

**Needs a ruling before the lead realises or scores anything**

1. **Which attributes count as adherence.**
   - Protocol line 54 lists key tonic, mode, tempo, metre and genre. Protocol line 26 and supplement line 14 say each brief has
     at least three non-null attributes, and supplement line 67 allows up to 5 values per seed.
   - Report lines 225-231 and the frozen code (brief_adherence.cpp lines 1167-1176 at 3190b5597) score only attributes
     stated in the brief's text, and never genre.
   - Under the code's rule, 7 briefs have one attribute (key tonic), 21 have two and 2 have three. No brief has a tempo
     verdict, because all 30 tempos are hints. Under the protocol's list the counts are three (7 briefs), four (21) and
     five (2).
   - Affected and left open: every adherence value, all three comparisons, T3 to T7. fill-record-deviation-001.md R-6 found
     the 1-to-3 count but did not compare it with the protocol's list.
2. **Which file is arm C's plan.** Commands line 239 and report line 184 say the "committed" plan; rulings line 243 says
   "committed or proposed". The only plan file kept is the generation plan text written from the accepted plan
   (real_validation.cpp lines 3005 and 3208 at 3190b5597). It does not hold the role edits that are in the route's final song.
   Affected: every arm C and C2 value.
3. **A plan that realises at only some seeds.** Report lines 287 and 315 and fill-record-deviation-001.md R-1 make it a
   failed cell, 0 under intention to treat. Rulings line 244 gives 0 only when no usable plan exists. Affected: any cell
   with 1 to 4 realised seeds; none is known yet.

**Affects a reported count**

4. **Truncated role answers.** Commands line 258 and report line 411 count answers with ok=false or stop reason max_tokens.
   Commands line 255 describes them as ok=false, and rulings lines 233 and 1285 use that narrower count (39 for all of RC1).
   - T7 uses the literal rule: 90 in arm C (28 of 30 cells) and 85 in C2 (26 of 30). The narrower count is 3 and 3.
   - Over RP-031 and the supplement, 462 role answers stopped at the limit: the 39, and 423 with ok=true.
   - The frozen code also rejects the second kind (toolloop.cpp lines 124-126, role.cpp line 422). So rulings §70's count of
     songs with a possible silent offline part may be too low. How many roles really fell back is open.
5. **R-1 P022 sample 2.** Rulings lines 251-252 leave it out of the main count. xc08-10-checks.md line 136 and experiments.md
   section 6.5 count 90 failures. Section 4 shows 89 plus 1.
6. **Repairs in arm C.** lanes/waiting-steps-2-5.md (step 2b) and lanes/fill-runbook.md section 3.6 name `plan.attempt` as a
   number. In result.json it is an event id. T1 uses `plan.provenance.repairTurns` instead.

**Small, or already settled**

7. **R-5 rank (D1).** The checklist (line 139) and this step's brief list it as owed. Rulings §3b record it as run and passed
   on 2026-12-10, and 30 rank.json files exist in rc1-supp/R5-D2-rank. The lead need not repeat it.
8. **Arm R seeds.** Report line 35 gives five engine seeds to "every arm" and T2 asks for "all 5 seeds"; protocol line 34 runs
   arm R at seed 1 only. Arm R's T2 "realises" cell is open.
9. **Wall time of arm D.** Report line 270 says first dispatch to last result; fill-record-deviation-001.md R-4 says the sum
   over the 10 plans. T1 uses the sum, as that note governs.
10. **Zero differences.** No registered text says how the test treats them. The tool's default drops them.
11. **Where the Holm family is registered.** It is in supplement line 31. Protocol line 50 says no tests. Report lines 12-15
    already settle this: the tests come from the supplement and are exploratory.
12. **Engine seeds 6-10** (checklist lines 235 and 258): whether to run them is still undecided.

## 6. Limits of this step

- Not run or checked here: any product binary, plan validation, compilation, realisation, ranking or adherence.
- Exposure: while looking at the field names of one result.json (stage 2, C P007), the author's screen also showed that
  song's technical metric values. They were not recorded or used, and no choice here depends on them.
- The "values first seen" line of the fill runbook (section 8) was written after the files were read, not before.
- The author filled these tables, so the non-writer review in the fill record is still owed.
