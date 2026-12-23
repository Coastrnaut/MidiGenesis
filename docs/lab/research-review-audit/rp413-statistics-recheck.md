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

Branch research-runs65, from research/paper c601d0353d or later. Document work only: no product program, no model, no network. No paper,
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
