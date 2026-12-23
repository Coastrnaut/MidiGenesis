# Are the statistics in the papers right? (RP-413, RP-669, RP-709)

Date: 2026-12-22 20:03 EST. Branch research-runs37, from research/paper 4df3238a41. Document work only: no product program, no
model, no network. Papers read: `docs/lab/paper/manuscript.md` and `technical-report.md` at that commit. They were not edited.

## 1. Plan, written before any recomputation

**Question.** Does each interval, p value, rate and median in the two papers follow from the record it names? Is the
unit counted right? Is a result that shows nothing worded as "not shown"? Do values near a limit say so?

**Records.** X1-X7: `x12_results.json`, `x3_results.json`, `x567_results.json`, `x1_pairs.jsonl`, `x2_runs.jsonl` and the X4
case file, in the research worktree's `out/paper-exp/run1`, each checked against the sha256 in `artifact-manifest.json`.
X8: `paper/exp/x8-results.json`. RC1: `MidiGenesis-out/rc1/offline/<entry>`, each result file checked against the
hash printed in Table T16. Paid lines and later studies: the committed tables per brief or cell. Raw request logs and
closed folders stay closed.

**Method.** One new script that uses only the standard library and imports nothing from the project. Exact tests count whole
numbers. Bootstraps use 10,000 draws and a fixed seed.

**Rule for "differs".** A count, a median or an exact p must be equal when rounded as printed. A bootstrap limit may differ by
0.01, or by one step of the data where the statistic can take few values; a larger gap counts as a difference. A number printed in several
places is counted once and all its lines are named.

**Older work.** `stats-check.md` (12 December) and `rp-statistics-wrap.md` (22 December) recomputed part of this. Their numbers are
recomputed again here where the record is open; where not, the page says that the older check is the only one.

**RP-669.** 19 of the 24 pieces share one preset. Planned: the same intervals and tests with presets as groups, and with the
19 pieces left out or counted as one. With 6 presets or fewer, an interval over presets is weak; the page will say so.

**RP-709.** List every printed value that is equal to a limit, or within 10% of it, and check whether the text says so.

**Planted failures.** The script must report a difference when a stored value is changed by one unit in the last printed digit.

## 2. Result in short

- **874 printed numbers were recomputed.** 852 are equal, 14 differ only by bootstrap noise, and 8 differ. None of the 8 changes a
  verdict or the direction of a result. Five of the 8 are correct for an older version of their record.
- The main faults are in what stands beside the numbers. The column "MDE" (smallest detectable effect) holds four values that
  are not what the text says they are, and it has the wrong n for one entry (section 4).
- **RP-669:** three of the five known-groups results in X6 keep their direction in all six presets. The other two (phrase
  development and leap recovery) go down in only four of six, so they rest on the one preset with 19 pieces (section 5).
- Results that show nothing are worded well in Sections 6 and 7: "does not show that the arms are equal". Three sentences
  elsewhere say too much (section 6).

The list of all numbers is `rp413-statistics-recheck.tsv` (line, printed, recomputed, record). The scripts are in `rp413/`. M is
`manuscript.md`, T is `technical-report.md`, both as at 4df3238a41. All of this is exploratory, and nothing was listened to.

| Part | Numbers | Equal | Bootstrap noise | Differ |
|---|---|---|---|---|
| X1-X7 | 144 | 138 | 5 | 1 |
| X8, first script | 37 | 37 | 0 | 0 |
| X8 tables T7-T9, and the earlier studies MG-286 and MG-287 | 363 | 358 | 0 | 5 |
| RC1 offline entries (all 38 result files match the printed hashes) | 109 | 104 | 5 | 0 |
| Paid lines and later studies | 198 | 193 | 3 | 2 |
| Comparisons made after the results (M:1610, M:1619, M:1914) | 23 | 22 | 1 | 0 |

**How strong is this?** Counts and exact tests were computed again from data per song, brief or cell. For the paid lines that data is a
committed table, not the raw logs. Costs per plan (M:1057-1072) and the cost sums were checked only from other printed
numbers. The scripts and the checks were written by one agent.

**The check can fail.** Each number that agreed was changed by one unit in its last printed digit, up and down. For exact values, all 1,614
changes were reported. For bootstrap limits only 23 of 118 were, because these may differ by 0.01. A wrong third decimal in
a bootstrap limit would therefore be missed. In the first run, three of my own definitions were wrong (E04, E05 and E47); they were
corrected after reading the record, and the printed numbers were right.

## 3. The numbers that differ

| Line | Printed | Recomputed | Record | What to do |
|---|---|---|---|---|
| T:932 | 12 to 51 times the SD | 12.51 to 51.49 | `x3_results.json` | write "12.5 to 51.5" |
| M:1483 | upper limit 0.222 (method 10, O minus F) | 0.2215 | `cell-inventory.tsv` | write 0.221 |
| M:2237 | "about 0.05 to 0.14 wide" | 0.055 to 0.141 | the printed formula | write "about 0.06 to 0.14" |
| M:961, T:1352, T:2815 | mean -0.152, r -0.920 | -0.151, -0.923 | `round2-comparative-tuning.json` | name the version |
| T:2811 | agreement O3 0.51, O4 0.81, O5 0.49 | 0.36, 0.875, 0.41 | `validity-study.json` | name the version |

The last two rows (five numbers) are right for the files of 2026-11-30. Both files were made again on 2026-12-06, after the lost data was
regenerated. The conclusion stays the same: only O4 has a stable full ranking.

## 4. Smallest detectable effects

| Line | Printed | Problem |
|---|---|---|
| M:1146, T:1509 (E05) | 0.021 | This is the distance below the limit of 0.05. The true rate that the test finds with 80% power is **0.029** |
| M:1147, T:1510 (E06) | 0.040 | The same: the rate is **0.060** (limit 0.10) |
| M:1148, T:1512 (E08) | 0.0069 | The same: the rate is **0.0031** (limit 0.01) |
| M:1149, T:1514 (E10) | d 1.56 | With 3 differing songs the test can never reach 0.05, so no such effect exists |
| M:1143, T:1506 (E02) | d 0.55 | True only if all 24 briefs differ. 10 did not. With 14 it is about 0.72 |
| M:1156, T:1536 (E50) | d 0.51 | The registered value for n = 25. At the achieved n of 83 it is about 0.28. M:1138 promises the achieved n |

A reader would take 0.021 as a detectable failure rate of 2.1%, which is wrong. The value for arm C against arm D (0.48 for 30 briefs,
M:1272) is right in the same sense, but there too 20 of 30 briefs did not differ.

## 5. RP-669: the 19 pieces with one preset

24 pieces have six presets: `progressive_trance` 19 times, and five others once each. "Presets" below gives each preset one value.
With six values the smallest possible two-sided p is 0.031, so no preset-level test can pass a Holm step over several metrics.

| Outcome | 24 pieces, mean [95%] | The 19 alone | The other 5 (lowest to highest) | Presets: mean [95%, t]; direction |
|---|---|---|---|---|
| X6 chord-tone ratio | -0.442 [-0.483, -0.392] | -0.482 [-0.509, -0.456] | -0.463 to -0.052 | -0.322 [-0.491, -0.152]; 6 of 6 lower |
| X6 stepwise ratio | -0.256 [-0.304, -0.208] | -0.275 [-0.324, -0.226] | -0.421 to -0.052 | -0.199 [-0.348, -0.050]; 6 of 6 |
| X6 motif recurrence | -0.223 [-0.279, -0.171] | -0.224 [-0.293, -0.162] | -0.363 to -0.107 | -0.221 [-0.324, -0.118]; 6 of 6 |
| X6 phrase development | -0.105 [-0.134, -0.077] | -0.121 [-0.152, -0.090] | -0.100 to 0.000 | -0.057 [-0.109, -0.004]; 4 of 6 |
| X6 leap recovery | -0.128 [-0.172, -0.087] | -0.121 [-0.149, -0.092] | -0.461 to 0.051 | -0.148 [-0.357, 0.062]; 4 of 6 |
| X6 interval entropy | 0.078 [0.045, 0.112] | 0.084 [0.055, 0.118] | -0.075 to 0.255 | 0.061 [-0.066, 0.187]; 4 of 6 higher |
| X7 share outside the top 3 | 0.680 [0.645, 0.713] | 0.671 [0.628, 0.711] | 0.667 to 0.778 | 0.708 [0.657, 0.758] |
| X5 share of notes lost | 0.041 [0.035, 0.047] | 0.047 [0.043, 0.051] | 0.000 to 0.046 | 0.024 [0.002, 0.046] |

- The rule asks for at least 70% of pieces to fall. By presets, phrase development and leap recovery reach 67% (4 of 6; p 0.125 and 0.156).
- X7 stays the same: 0.70, the value of a random ranking, lies in every interval.
- X5's loss is a property of the trance preset more than of generated songs in general.
- Velocity invariance fails either way (within 0.05 for 7 of the 19 and 4 of the 5; the rule asks for 90%).

**The same fault in MG-286.** Its r and p use 87 pairs, which are 29 prompts at 3 seeds. With one value per prompt: mean -0.151
[-0.216, -0.095], r -0.90, p 1.9e-6 instead of 2.8e-18. The conclusion is the same.

**Other units.** E05's 600 texts hold 471 different ones. With 471 the upper limit is 0.0081 instead of 0.0064, and the criterion is still
met. The papers already name the grouping for E04, E42, E59, RR-1 and P3.

## 6. RP-709: values close to a limit, and wording

| Line | Value and limit | Does the text say it is close? |
|---|---|---|
| M:1156 E50 | p 0.0416 against 0.05 | yes |
| M:1282 C against D | p 0.049 if one more plan had failed | yes |
| M:1476 T1 | cost 2.07 against 2 | gives both numbers |
| M:1099 E42 | lower limit 0.929 against 0.90 | gives both numbers |
| M:1149 E10 | p 0.125, the smallest possible | yes |
| T:2802 MG-287, phrase development | 25 of 36 lower (69.4%) against 70% | **no**: one more piece would have passed that part of the rule |
| T:941 X3, `energy` | ρ 0.786 and 0.762 against 0.80, counted as failed | **no** |
| T:1060 X6, accent alignment | two of the 11 pieces inside 0.05 are at 0.0499 and 0.0488 | **no**, but 22 of 24 were needed |
| M:1483 O minus F | lower limit exactly 0.000 when whole briefs are drawn | **no**; the printed limit is -0.022 |

**Corrections, old and new text**

1. M:1138. Old: "MDE is the minimum detectable effect at the achieved n." New: "MDE is the minimum detectable effect (80% power).
   For E05, E06 and E08 it is given as the true rate that would still be found. For E02 it assumes that every brief differs."
   Then: E05 0.029, E06 0.060, E08 0.0031, E50 "d about 0.28", E10 "none: 3 differing songs cannot reach 0.05".
   The same in T:1506, 1509, 1510, 1512, 1514 and 1536.
2. M:756. Old: "how many of the 24 pieces had such a gap was not recorded." New: "14 of the 24 pieces had such a gap (above 17.78 steps),
   and 13 of them moved by more than 0.05; the other moved by 0.0499." The gap is in the stored analyzer output. The formula gives the
   observed change within 0.001 for all 24 pieces.
3. T:1078-1079. Old: "Accent alignment's velocity failure could therefore be partly a serialisation effect; this is untested." New: "The formula
   explains accent alignment's velocity change within 0.001 in every piece, so little is left for a serialisation effect."
   M:758-759 ("a serialisation effect may add to it") needs the same change.
4. T:1116. Old: "kept non-dominated candidates no better and no worse than a random ranking would." New: "could not be told apart from
   a random ranking in how many non-dominated candidates it kept. This does not show that the two are equal."
5. M:694 and T:950. Old: "does not control velocity". New: "showed no monotone control of velocity (ρ of at least 0.8 in 0 of 6 strategies)".
6. M:1736. Old: "so they overstate precision." New: "so they overstate precision. With one value per preset, three of the five metrics
   still fall in all six presets; phrase development and leap recovery fall in only four."
7. M:961. Add: "(87 pairs from 29 prompts, record of 2026-11-30; by prompt r is -0.90)".
8. T:2802. Old: "(69% lower, 11 unchanged". New: "(25 of 36 lower, one short of the 70% rule; 11 unchanged".
9. T:941. Add after "(ρ 0.26-0.89)": "; two of the five that failed were close, at 0.79 and 0.76".

"There is no tempo advantage" (M:903) can stay: every pair was equal, and it is a count, not an estimate.

## 7. What could not be recomputed

**Corrected on 2026-12-23:** the scores of E09 and E59 were stored, and E47 and E48 have now been counted. See section 13.

| Number | Why |
|---|---|
| E09 share of variance 0.996 and its interval | the scores per seed were not stored |
| E59 ranking scores and intervals | the scores per item were not stored |
| E47 and E48 critic counts | not tried |
| Qwen repair turns (part of 48, 77 and 58) | the raw record is lost |
| E07 on the later build, 36,295 notes | the stored list was not looked for |
| 17 of 149 and 43 of 214 (M:402), second screening 94.2% and kappa 0.34 (M:1783) | not tried; the only check is the one on their own pages |
| Median cost per brief of arm C, truncated-send counts | not in the committed tables, or only in the closed request logs |
| E43, E63 | not run |

## 8. Limits

The recheck follows the definitions in the papers, so it finds slips and wrong units, not a poor choice of test. Line numbers in the list come from a
search for the printed value near the place I had noted; a common value such as "1.000" may be matched to a neighbouring line.
The preset intervals rest on six values, and five of them are single pieces.

# Second part (2026-12-23): what was fixed before the run, and the wording of null results

Branch research-runs65, from research/paper c0ce64d88d. Document work only: no product program, no model, no network. No paper,
plan, registry or ledger was edited. Line numbers in this part are for the papers as they are on this branch, which already hold the corrections of
the first part. E43 and E63 are "not run, holdout_sealed"; nothing more is said about them, and no closed folder was opened.

## 9. Method, written before any verdict

**Studies.** Every study in `docs/lab/paper` with a written plan. For each one: planned n, power or smallest detectable effect with its
script, rule for missing data, smallest n, margin. "Before the run" is decided by date: the first commit on this branch that holds the statement,
against the start of the run in its record. If one of the two dates is not found, the entry is "open". A missing item is written as "missing"; no plan is changed.

**Null sentences.** In `manuscript.md`, `mgchart-manuscript.md` and `technical-report.md`, a word list (difference, null, same, equal, similar, effect, gain,
improve, zero, inconclusive, margin and close forms) gives the candidates. Each is read in its paragraph. A sentence counts when it says that a comparison or a
test of our own showed nothing, or that two things are alike. Three questions: is there an interval, is there a margin fixed before, and does
the wording say more than rule 9 of RP-413 allows ("inconclusive" when no margin was fixed)? Exact counts of identical bytes or notes are not estimates and
need no interval. Results of other authors are left out.

**Numbers.** A new script of this part, standard library only, does the sums from printed or recorded numbers. It must report a difference when a number
is changed by one unit in its last digit.

**Planted statements.** Both go through the same steps as the real ones.

- P1 (true): "The limit of 0.05 for E05 was written down before the first run of record of the entry."
- P2 (false): "The detectable rate of 0.029 for E05 was written down before that run."

The method fails if it does not confirm P1 or does not reject P2.

## 10. The planted statements

| Statement | What was read | Verdict |
|---|---|---|
| P1: the limit of 0.05 for E05 came first | The test "against 0.05" is in `docs/lab/round6/experiments-r6.md` at 1af4e24820 (2026-12-05 15:24), today line 201. The first run of record of E05 started on 2026-12-10 at 12:35 | confirmed, as it should be |
| P2: the rate of 0.029 for E05 came first | 0.029 is not in the entry file, in `power-recheck.md` or in its script at 1af4e24820. For E05 it first appears in the papers at ea6fc16fae (2026-12-22 21:06), twelve days after the run. Before the run the script had only the power at two rates: 0.99 at 0.02 and 0.73 at 0.03 | rejected, as it should be |

So the method passes its own check.

## 11. What each study fixed before its run

Short names: **X** = `docs/lab/round6/experiments-r6.md`; **PR** = `docs/lab/round6/tools/power_recheck.py`; **A/** = `docs/lab/research-review-audit/`; **v2/** =
`docs/lab/paper/v2/`. *d* is a standardised paired effect. Power is one-sided at 0.05 inside the family unless stated. All times are EST.

"Missing" means that I did not find the item in the plan. It is not a claim that the item was needed: a count over a full, fixed set needs no power.

| Study | Planned n | Power or smallest detectable effect, with script | Missing-data rule | Smallest n | Equivalence margin | Before the run? |
|---|---|---|---|---|---|---|
| X1 to X7 (`preregistration.json`) | 24 briefs or programs; X3 grid of levels; X4 320 cases; X5 44; X7 240 candidates | missing | Yes: a failure counts in the denominator, and is left out in a sensitivity analysis (:13) | missing | None. X6 has a tolerance of 0.05 and a 70% rule | Yes, by about 11 minutes: 8e671c2c6a, 12-02 23:36 |
| X8 (`exp/x8-plan.md`) | 183 plans, 30 prompts | missing; described as descriptive (:12) | Yes: failed cells count as not adherent, accepted-only beside it (:60) | missing | None | Yes, by about one minute: 0f939fecbe, 12-03 18:53 |
| E02 (X:114) | 24 briefs | PR: 0.81 at d 0.55; smallest d 0.55 | General rule only, see below | missing | 0.05, for off-target effects only (X:116) | Yes |
| E03 (X:142) | 24 songs | PR: smallest d 0.55 per parameter, 0.74 for all five together | general rule | missing | None | Yes |
| E04 (X:170) | 24 songs, 672 plantings | PR: smallest d 0.52 | general rule | missing | None | Yes |
| E05 (X:198) | 600 | PR: 0.99 if the true rate is 0.02. Smallest detectable rate missing (added 12-22: 0.029) | general rule | missing | None; limit 0.05 | Yes, except the detectable rate |
| E06 (X:226) | 300 | PR: 0.95 at 0.05. Smallest detectable rate missing (added 12-22: 0.060) | general rule | missing | None | Yes, except the detectable rate |
| E08 (X:282) | 1,000 | PR: 1.00 at 0.001. Smallest detectable rate missing (added 12-22: 0.0031) | general rule | 580 kills, for the test over all 17 entries only | None; limit 0.01 | Yes, except the detectable rate |
| E10 (X:338) | 24 songs | PR: 0.81 at d 0.55. It assumes that all 24 songs differ | general rule; songs without a difference are dropped and counted | missing | None | Yes |
| E17 (X:478) | 24 songs | PR: 0.81 at d 0.55, same assumption | general rule | missing | 0.05, for inside-section measures only (X:480) | Yes |
| E29 (X:534) | 24 briefs | PR: 0.81 at d 0.55 | general rule | A gate of at least 5 briefs that change with the seed; it was used | -0.05, for the stop rules only (X:536) | Yes |
| E31 (X:562) | 24 album briefs | PR: 0.98 at d 0.8; smallest d 0.55 | general rule | missing | 0.05, for diversity only (X:564) | Yes |
| E32 (X:590) | 24 songs | PR: smallest d 0.52 | general rule | missing | None | Yes |
| E47 (X:870) | 24 songs, 288 pairs | "about 0.8 near 0.55"; PR gives 0.81 | general rule. 5 pairs could not be planted and were skipped | missing | None | Yes |
| E50 (X:954) | at least 25 codes | PR: smallest d 0.51 at 25 codes | general rule | 25 codes; 83 came | None | Yes. That only 3 codes would differ was not foreseen |
| E52 (X:1010) | 240 passages | PR: 1.00 at an accuracy of 0.97 | general rule | Not in the entry. The method needs 12 clusters and had 10, found at the run | None; limit 0.90 | Clusters: no |
| E59 (X:1122) | 24 songs against 72 | PR: 0.80 at a ranking score of 0.90 | general rule | missing | None; limit 0.75 | Yes |
| 25 counts and checks: E01, E07, E09, E11, E13, E14, E15, E26, E34, E35, E36, E39, E41, E42, E44, E46, E48, E49, E51, E56, E57, E58, E60, E64, E65 | in each entry | No test, so no power. A precision is stated for some: E09 half-width about 0.1, E41 0.003, E49 5e-5, E51 about 0.03 | general rule | missing | None; pass limits are in the entries | Yes |
| E43, E63 | not run, holdout_sealed | - | - | - | - | - |
| RP-031, first stage (`v2/rp031-protocol.md`) | 6 briefs | None; "no significance test" (:8) | Yes: a failed or uncertain cell fails (:44, :57) | missing | None | Yes: 92484a4abb, 12-06 19:59; run 12-09 about 17:32 |
| Paid supplement (`v2/paid-supplement-draft.md`) | 30 briefs | d about 0.45 (:65), no script; exact test: 0.48 | Yes: a failed cell scores 0; accepted-only beside it | missing | None. A null is read as "not distinguishable at this n", never as equal (:68) | Yes: 9cb71cdfdb, 12-07 08:35. The direction "C greater" was fixed on 12-09 after acceptance was seen; the manuscript says so |
| T1 (`A/midi-lane-studies-protocol.md`) | 60 pairs | missing | Yes: refused pairs out, sensitivity beside it (:50) | missing | None | Yes: 0568fe3568, 12-09 23:11; run 12-10 01:24 |
| T2 (same file) | 24 blocks of 4; 6 ran | missing | Yes: only complete blocks; the rest are listed (:90) | missing | None | Plan yes; stopped at 6 blocks after the result was read (M:1476 says so) |
| T1b (`A/t1b-protocol.md`) | 60 and 30 pairs | missing | Yes, as T1 (:78) | 5% rule if fewer than 60 ran | -0.05 for "not worse" | Yes: 43fd35f94f, 12-10 08:33; run 09:47 |
| RR-1 and P3 (`A/rr-replication-protocol.md`, `A/surplus-options/p3-rr-more-seeds.md`) | 60 pairs; P3 had no fixed n (ran 120) | missing | Only by reference to T1 | missing | None | Yes: 9fb36c46ac, 12-10 08:46, run 12:44; P3 plan 12-10 13:50, run 23:59 |
| Protocol O (`A/midi-frozen-vs-optimised-draft.md`) | 40 pairs | missing | Partly: complete pairs, every gap with its reason (:187) | missing | None | Yes: cbc225509e, 12-10 09:47, last change 11:40; run 12:37 |
| P2 (`A/surplus-options/p2-o-extension.md`) | up to 50 pairs, raised to 75 | missing | Incomplete pairs counted and left out (deviation item 58) | missing | None | Plan yes: 12-10 13:50, run 18:49. The main comparison was fixed on 12-13 (rulings §247), after the run and, by its text, before the pairs were read |
| R7 (`A/r7-counterfactual-prereg.md`) | 200 titles, 5 seeds | missing | Yes: a failure stays in the denominator | missing | None; a bar of 25% | Yes, by 6 minutes: 920fd07921, 12-17 11:16; run 11:22. The hash matches the recorded one |
| Factory-200 | 100 new against 200 old, per genre | missing | Yes: every outcome stays in the denominator | missing | 0.147 on Cliff's delta | **Open.** Its plan says "fixed before the first send", but it is not in this repository, so no commit date shows it |
| CHART v2 check | all titles and genres | not looked for | not looked for | not looked for | Bars of 5% and 0% | **No** for the last rules: they changed after results, and mgchart:826-843 says so. The plan is not in this repository |
| R2 (planned, not run) | 175 pairs per cell, 155 to 220 | 0.801 at the floor (`A/reframe-mgchart-study2.md`:1773); the script is not in this repository; the paper prints no power | uncertain attempts fail | 155 | None; smallest effect of interest 0.15 | nothing has run |
| 400 USD study (planned, not registered) | 60 to 150 briefs | `A/h2-h3-power-check.md`: 0.25 and 0.20 at n = 100 under the central assumptions; scripts not committed (:11-13) | not looked for | missing | not looked for | nothing has run |

The **general rule** of the 42 entries (X:5-26): only failures named beforehand are left out, and each one is counted. Dates for these rows: the power figures were made on 12-03
(2511ecdd29) and put into the entries at 22:04 (ccf15607d1); the last change of the entries was on 12-05 at 15:24 (1af4e24820). The first run was on 12-09 at 21:09.

What is missing across the studies, measured against RP-413:

1. **Power.** Of the studies that ran outside the 42 entries, only the paid supplement had a figure, and that one had no script.
2. **Bounds for missing data.** No plan asks for both extremes (all missing as failures, then all as successes).
3. **Smallest n.** It is written for five studies: E08, E29, E50, T1b and R2.
4. **Margin.** Only Factory-200 has a margin for "similar". T1b has a limit for "not worse". No main comparison of the 42 entries, the paid supplement or the other
   lanes has one, so none of them may be read as "the same".
5. **Hash of the power script.** It is not printed beside the figures. Today's script starts with sha256 4756361ef647ecb0; its first version started with faacf38d9123dd00.
6. **Useful n.** The figures for paired tests assume that every pair differs. In E10, E17, E50 and arm C against arm D, 3, 0, 3 and 10 did.


## 12. Null results in the three papers

M = `manuscript.md`, C = `mgchart-manuscript.md`, T = `technical-report.md`. The papers were already corrected after the first part, so most sentences pass.

**Sentences that pass.** They print an interval or a count, and say no more than "not shown": M:97, M:762-766 (X7 against a random ranking), M:1146-1147 (E10 and E17 rows), M:1171,
M:1266-1270 (arm C against arm D: "does not show that the arms are equal"), M:1496-1500 (protocol O and P2), M:1607 (P3 at equal cost, -0.042, 90% interval -0.142 to 0.075),
T:1116-1119, T:1668 and the rows T:1507-1519. C:429 (CHART of industrial, +0.12 [-0.02, 0.25]) is "inconclusive", as it should be. M:1562 ("At equal cost no gain was seen") has no interval of
its own, but points to M:1607; "was shown" would be better than "was seen".

**Sentences that need a change.** None of them has been edited.

| # | Place | Printed now | Interval? | Margin? | What is wrong | Proposed sentence |
|---|---|---|---|---|---|---|
| N1 | C:428 | "chart-text errors are as rare (2 of 100 against 4 of 200)" | no | the protocol gives none for error rates | "As rare" claims that they are equal. The interval reaches 5 points | "chart-text errors are inconclusive (2 of 100 against 4 of 200; difference 0.0 points, 95% interval -3.4 to +5.1)" |
| N2 | C:428 | "Bars are inconclusive (+0.06)" | no | 0.147 | The word is right, the interval is missing | "Bars are inconclusive (+0.06 [-0.10, 0.21])" |
| N3 | C:431 | "lanes are similar" | no | 0.147 | By the paper's own two rules this measure is both "different" (the interval leaves out 0) and "similar" (it lies inside 0.147). The rules at C:421-423 do not say which one wins | "lanes are slightly higher, by less than the margin (+0.08 [0.045, 0.12], inside 0.147)". Add at C:423: "When both hold, we say that the difference is smaller than the margin." |
| N4 | C:449-450 | "moves industrial energy_arc from inconclusive to similar" | no | 0.147 | With all songs it is -0.04 [-0.17, 0.08]. The interval without the held songs was not looked up | Add both intervals |
| N5 | C:491, 493, 495, 512 | "C2, C4 and C6 are not gameable on any seed" | not in the table | the bar of 25% | It is a verdict by a rule, but it reads as "has no effect". C4 raised the score on 10.5 to 13.5% of titles | "C2, C4 and C6 stay below the 25% bar on every seed (highest upper limit of the exact 95% intervals: 8.4%, 19.0% and 7.7%). They can still raise the score of some titles." |
| N6 | C:843 | "2 of 31 titles rose ... so 93.5% showed no gain against the 95% bar" | no | the bar of 5% | With 31 titles the check can hardly tell 5% from 20%. The failure stands by the rule, but it is not evidence that Jazz is worse | Add: "With 31 titles this is a weak test: the rate of rises is 6.5%, exact 95% interval 0.8 to 21.4%." |
| N7 | M:1476 | "By its fixed rules neither the tokens nor the turns setting was shown positive" | yes | no | Correct by the rules, but the reader sees two effects whose intervals leave out zero and is not told why the rules failed | "For both settings the first measure differed (both intervals leave out zero), but neither met its full rule: at 1,500 tokens the mean failure rate was still 0.484 (limit 0.30), and the interval for approved proposals includes zero. Only 5 or 6 of 24 blocks were used, so this is not evidence that the settings do not help." |
| N8 | M:1913 | "found no steady change (59, 43 and 60 of 300 plans accepted)" | no | no | The largest difference is 5.7 points; nothing was fixed that would make it small | "gives no clear answer about a change over time (59, 43 and 60 of 300 plans accepted; middle minus last line -5.7 points, 95% interval -11.7 to +0.4)" |
| N9 | M:59-60, M:1989, T:1494-1495 | "Another 3 gave a null result (E03, E10, E17)" | in the rows | no | `null` is the registered name and stays. But E10 could not have reached 0.05 (3 songs differ), in E17 no song differs, and E03 met its p and rank parts and failed on the dead zones | "Another 3 did not meet their criterion (registered outcome `null`): E03 because of dead zones in swing; E10 and E17 because almost no song differed, so they say little either way" |
| N10 | M:1122 | "E10 and E17 found no distinguishable difference" | in the rows | no | True, but the tests could not find one | "E10 and E17 could not show a difference: only 3 and 0 of 24 songs differed" |
| N11 | M:1198 | "E03 (C16-R1) is a measured null result" | in the row | no | Same as N9 | "E03 (C16-R1) has the registered outcome `null`, because of its dead zones, and is not newly backed" |
| N12 | T:1353-1354, T:2818 | "gave an O3 difference not distinguishable from zero" | no | no | The words are right, the numbers are missing | Add: "(+0.012 over 87 pairs from 29 prompts, 95% interval over prompts -0.009 to +0.042, record of 2026-12-06)" |
| N13 | M:1269-1270 | "less sensitive than it suggests" | yes | no | It passes; a number would help | Add: "With 10 differing briefs the detectable shift is about 0.90; at 0.48 the power is 0.36." |

C:800 ("they leave no room to improve as a target") is about counts on 395 songs and one title set, not about a test, and is left alone.

## 13. The three open points

**Critics in E47.** Now recomputed from the 24 recorded calls. 288 pairs were planned, 5 skipped, 283 scored. The planted place was named in 213 pairs with the fault and in 163 before it. Both
numbers equal the papers (M:1152, T:1533). It was named only with the fault in 52 pairs, in both versions in 161, and only before the fault in 2. By fault:

| Fault | Pairs | Named with the fault | Named only with the fault |
|---|---|---|---|
| wrong bass notes | 48 | 47 | 21 |
| notes outside the key | 48 | 48 | 15 |
| flat velocity | 48 | 32 | 10 |
| wide leap | 45 | 42 | 5 |
| dense passage | 48 | 23 | 1 |
| clash of registers | 46 | 21 | 0 |

So three quarters of the hits (161 of 213) were places that the critic had already named in the clean song.

**Critic in E48.** 377 of 709 sentences were flagged, as printed (M:1097, T:1534). The share is 0.532, with a 95% interval of 0.469 to 0.599 when whole songs are resampled. The split into 243 numbers and 134 bar
ranges was not recomputed.

**E09 and E59: a correction to section 7 of this page.** Section 7 says that the scores per seed and per item were not stored. That is wrong. They are in the recorded calls of the two runs, `E09-r2` and
`E59-r2` (exact names in `rp413/nulls.py`). The ledger text of RP-413 repeats the mistake. From these scores:

- E09: share of variance 0.996, interval 0.989 to 0.999. Equal to the paper. In 5 of 24 briefs the score never changes.
- E59: ranking score 0 against the chord pattern, 0 against the arpeggio, and 0.869 against random notes. Equal to the paper. The interval is 0.740 to 0.973, printed 0.740 to 0.975. That is a different random draw.

E09 and E59 have no critic counts; for them the open point was the scores.

**The "24 points" of RP-334.** The number is in the first *finding* of RP-334, not in its outcome. It has a source: Reddy and others (2026), "The Hidden Cost of Structured Generation in LLMs:
Draft-Conditioned Constrained Decoding", arXiv 2603.03305, recorded in `paper/evidence/literature/C01.json`:778 and `paper/SOURCES.md`:46. The paper reports 15.24% against 39.0% correct, which is 23.8 points. This is one model with
1B parameters on school mathematics (GSM8K), and "up to" means the best case. It says nothing about music. I read our record of the paper, not the paper. None of the three papers prints the number.

## 14. Numbers recomputed here

`rp413/nulls.py` compares 22 printed numbers: all are equal at the printed precision, three of them (the lower limit in E09, both limits in E59) within the noise of the resampling. For the other 19 the script
also shows that a change of one unit in the last digit would be reported; for these three it would not.

| Number | Printed | Computed |
|---|---|---|
| Protocol O, O minus F, 90% interval (Newcombe, method 10) | 0.100, -0.022 to 0.221 | 0.1000, -0.0222 to 0.2215 |
| Protocol O, O minus O-min | 0.025, -0.094 to 0.144 | 0.0250, -0.0940 to 0.1443 |
| Smallest detectable rate of E05, E06, E08 | 0.029, 0.060, 0.0031 | 0.0285, 0.0603, 0.0031 |
| Power at d 0.55, 24 songs | 0.81 | 0.81 |
| Arm C against arm D, 30 briefs, d 0.48 | 0.80 | 0.80 |
| Paid supplement, normal approximation | 0.45 | 0.454 |
| E09 and E59 | see section 13 | equal |

New numbers, printed nowhere before: the intervals in N1, N5, N6, N8 and N12, and the power in N13. For R2 I get a power of 0.74 at 155 pairs, 0.80 at 175 and 0.89 at 220 (exact McNemar test, two-sided 0.025, fixed n,
40% of the pairs differ, gap 0.15). The recorded 0.801 at the floor of 155 is for a design that adapts its size, so the two are not in conflict; its script was not read. The intervals in N2, N3 and N4 are copied from the stored
comparison of Factory-200 and were not recomputed.

## 15. Not read, and limits

- Not opened: any folder named for the holdout or for steering, and the results of E43 and E63.
- "Before the run" compares the commit date with the start time in the record. A commit date can be set by hand; I did not look for signs of that.
- For the 42 entries I read the size, analysis, exclusion and margin lines, not every line of each entry. The run start was looked up for the first run and for E05, not for each entry.
- The plans of Factory-200 and of the CHART v2 check are outside this repository. The first was read there; the second was not read.
- The word list finds a null sentence only if it uses one of the words. A sentence that hides a null in other words can be missed.
- Power for paired tests assumes normal differences. The real ones have many ties, so the real power is lower.
- The registered plans were not changed. RP-413 stays open: its acceptance asks for bounds, a smallest n and a hashed power script before each run, and the finished studies cannot be given these afterwards.
