# RP-339, RP-193, RP-411 and RP-031: what is done and what is open

Research, 2026-12-12 EST. Everything here describes exploratory runs. "Out" is the private results folder `MidiGenesis-out`, "tmp" is
`MidiGenesis-tmp`. Text for the papers is in [rp-paid-patches.tsv](rp-paid-patches.tsv); the papers were not edited.

| Item | State | Proposed ledger status |
|---|---|---|
| RP-339 | done when patches PP01 and PP02 are applied | passed |
| RP-193 | results done; a read by a second person is owed | in_progress until that read, then passed |
| RP-411 | open: own recount not finished, no patch written | stays pending |
| RP-031 | main result done; trace table and second read open | stays in_progress |

## 1. RP-339: MGL diagnostics and failed cells

| Finding | Value and denominator | Source of the number | In the papers |
|---|---|---|---|
| Codes outside the register | none in 3,575 seeded faults (25 for each of 143 codes: 119 errors, 24 warnings or notes) and 30 invalid cases | `docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md` lines 11, 17 and its last section, at 3190b5597 (sha256 717dbbcd...4e83). The current file has the same seeds | not cited before; PP01 (manuscript 3.2), PP02 (technical report 2.2) |
| Codes that no seed reaches | 76 registered codes | same file, "Registered codes without a seed" | PP01, PP02 |
| MGL constructs | 126 = 101 change notes + 9 validated only + 16 recorded only | manuscript line 322, technical report line 375 | cited |
| Same-pitch overlaps lost by the decompiler | 2,521 events in X5; 8 in X8 | manuscript Sections 5.5 and 5.8 | cited; PP01 adds the pointer in the MGL section |
| Tools offered and tools called | RP-031 arm B 30 of 30 cells called a tool, arm C 28 of 28, C2 26 of 26; X8: 6 of the 14 Claude plans and all 28 Qwen plans accepted without a repair turn, the X8 counts from a lost record | rp031-report-v2.md Table T1; manuscript Section 5.8 | cited |
| Failed X8 cells | 46 of 229: 37 without a compiler diagnostic, 4 syntax, 3 unknown names, 2 other checks. A grammar could have prevented at most 4, or 7 with the names listed in it | manuscript Section 5.8 and Table 7 | cited; PP01 adds the pointer |
| Grammar prompting helped more in other small languages | literature, no count of ours | `paper/archive/review-wave2/pl.md` from line 88; `paper/counterarguments.md` line 21 | kept there; no number is needed in the MGL section |

Limit: the seeds come from the same register that they check. The census shows that the diagnostics are consistent with the register, not that
they are useful or that model-written plans fail in these ways.

**Evidence line for the ledger:** "Census (3,575 seeded faults, 143 codes, 30 invalid cases; no unregistered code), construct counts and the
46 of 229 failed cells cited with denominator and source in manuscript 3.2 and 5.8 and technical report 2.2 (rp-paid-patches.tsv PP01, PP02)."

## 2. RP-193: supplement blocks R-1 to R-6

### 2.1 Definitions, written before any score of these blocks was opened

Written 2026-12-12 and committed before the first run of `rp_supplement.py` on the scores. Known at that time: which cells have a plan
(xc13-tables.md section 4), their cost, the names of the score files, the key confidences' file layout, and RP-031's own results. Not known:
any adherence value of R-2 to R-6. Nothing here is a test, and nothing is joined with RP-031's arms.

| # | Definition | From |
|---|---|---|
| 1 | Value of a song: the share of the attributes named in the brief's text that the song meets, by the frozen scorer's E63 rule. 7 briefs have one such attribute, 21 two, 2 three | rulings §182 item 1 |
| 2 | Value of a cell: the mean over engine seeds 1 to 5. A plan with a song at only some seeds is a failed cell; each is listed | §182 item 3 |
| 3 | "All cells": every planned cell, a failed one counts 0. "Cells with a value": only cells with songs at all five seeds | §182 item 3, §20.6 |
| 4 | R-1 brief P022 sample 2 is left out, so R-1 has 89 cells, all failures | §182 item 5 |
| 5 | R-3 brief P010 has an accepted plan and counts as a cell with a value. Its one lost role request is a failure of the route, not of the plan | §20.6, §65 |
| 6 | Arms C: the plan the route kept, not the final song | §182 item 2 |
| 7 | R-5: per brief, the plan with rank 0 in the stored ranking of that line (Out `rc1-supp/R5-D2-rank/<brief>/rank.json`, hash list D1-20261210.sha256, 93 of 93 equal). Ties go to the lowest seed. A brief without a valid plan counts 0. The ranking is not repeated | §3b, §182 item 8, §194 item 4; report step 6 |
| 8 | Per block: number of cells, cells with a value, median and range in both countings, and cells whose value is 1 | supplement plan §2.3 ("medians and ranges per effort") |
| 9 | R-2 and R-4: one row per effort. The medium rows are RP-031's samples, one row per sample (arm A samples 1 to 4, arm C samples 1 and 2), never averaged together | supplement plan §2.3; §190 |
| 10 | Spread over repeated samples: per brief the range and the SD (divisor n - 1), then their medians over the 30 briefs, failed cells counted 0. Arm B: sample 1 and R-1. Arm C: samples 1 and 2 and R-3. Arm C on P001 to P015: the same and R-6. Arm D: its first draw and R-5. This is the one place where the plan needs RP-031's cells beside the block's: it asks for the spread between samples. No average over samples is formed or printed | supplement plan §2.2; §198 item 2 |
| 11 | R-6 covers P001 to P015 only. Beside it, the other arm C samples are shown on the same 15 briefs | supplement plan §3, rank 6 |
| 12 | Songs with key confidence 0 are counted per block; no second scoring | §188, §198 item 3 |
| 13 | Three decimals, halves away from zero | fill rule X-1 |

Not defined in any registered text, so not given: the E57 rule, the route's final songs and truncation effects for these blocks.

**Sentence for every row that compares efforts or samples (rulings §190 item 3):** "In RP-031 arm C ran after arms A, B and D in every block, and
the repeat samples C2 and var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium cells. A change at the provider
over those hours cannot be told apart from a difference between arms."

### 2.2 Results

Source of every number: 675 of the 790 score files of these seven groups (in R-5 only the plan ranked first is read) in tmp `xc13/score-e63-20261212T144025/<group>/stdout/`, each checked
against tmp `xc13/XC13-FILES.sha256`; R-5's ranking from Out `rc1-supp/R5-D2-rank`, checked against `D1-20261210.sha256`; RP-031's cells from
tmp `xc13-tables-20261212T151907/values.csv`. Computed by [rp_supplement.py](rp_supplement.py); scores first opened at about 15:34 EST, after commit
46e0cbf78. The first run stopped before reading a score, because a brief without a plan has only an error in its ranking file; one line of the script
was changed for that. A second count that shares no code gives the same medians, ranges and counts for all seven groups.

| Block | cells | with a value | median, all cells | range | median, cells with a value | range | cells at 1 |
|---|---|---|---|---|---|---|---|
| R-1, arm B samples 2 to 4 | 89 | 0 | 0.000 | 0.000 to 0.000 | none | none | 0 |
| R-2, arm A low effort | 30 | 6 | 0.000 | 0.000 to 1.000 | 1.000 | 0.600 to 1.000 | 5 |
| R-2, arm A high effort | 30 | 17 | 0.500 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 | 15 |
| R-3, arm C sample 3 | 30 | 29 | 1.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 | 24 |
| R-4, arm C low effort | 30 | 19 | 1.000 | 0.000 to 1.000 | 1.000 | 1.000 to 1.000 | 19 |
| R-4, arm C high effort | 30 | 30 | 1.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 | 24 |
| R-5, arm D second draw, plan ranked first | 30 | 20 | 1.000 | 0.000 to 1.000 | 1.000 | 1.000 to 1.000 | 20 |
| R-6, arm C sample 4, P001 to P015 | 15 | 14 | 1.000 | 0.000 to 1.000 | 1.000 | 0.400 to 1.000 | 13 |

- "All cells" counts a failed cell as 0. Cells with a value hold different briefs in each row, so their medians are not compared.
- No plan gave songs at only some seeds. No song had key confidence 0 (790 songs).
- Two rows with a provider failure counted as 0 (§20.6): R-1 with P022 sample 2, 90 cells, median 0.000. R-3 with P010 as 0, 28 cells with a value,
  median 1.000, 23 cells at 1.
- A median of 1 means little here: most briefs have one or two scored attributes. It is no measure of musical quality.

**Medium effort, from RP-031, one row per sample (not averaged, not joined with the rows above):**

| Sample | cells | with a value | median, all cells | range | median, cells with a value | range | cells at 1 |
|---|---|---|---|---|---|---|---|
| Arm A, sample 1 | 30 | 13 | 0.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 | 11 |
| Arm A, sample 2 | 30 | 16 | 0.167 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 | 12 |
| Arm A, sample 3 | 30 | 14 | 0.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 | 12 |
| Arm A, sample 4 | 30 | 14 | 0.000 | 0.000 to 1.000 | 1.000 | 0.200 to 1.000 | 13 |
| Arm C, sample 1 | 30 | 28 | 1.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 | 24 |
| Arm C, sample 2 | 30 | 26 | 1.000 | 0.000 to 1.000 | 1.000 | 0.800 to 1.000 | 25 |

**P001 to P015 only, beside R-6:** arm C sample 1: 14 cells with a value, 11 at 1; sample 2: 13 and 12; R-3: 15 and 11; R-6: 14 and 13. All four
medians over the 15 briefs are 1.000.

**Spread between samples of the same brief (failed cells count 0):**

| Arm | samples | briefs | range, median | range, smallest to largest | SD, median | briefs with range 0 | a plan in some samples only |
|---|---|---|---|---|---|---|---|
| B: sample 1 and R-1 | 4 (P022: 3) | 30 | 0.000 | 0.000 to 0.000 | 0.000 | 30 | 0 |
| C: samples 1 and 2 and R-3 | 3 | 30 | 0.000 | 0.000 to 1.000 | 0.000 | 21 | 6 |
| C, P001 to P015: the same and R-6 | 4 | 15 | 0.200 | 0.000 to 1.000 | 0.100 | 7 | 3 |
| D: first draw and R-5 | 2 | 30 | 0.000 | 0.000 to 1.000 | 0.000 | 19 | 11 |

The sample counts differ, and a range grows with the number of samples, so the rows are not compared with each other or with arm A's
(median range 1.000, SD 0.500 over 4 samples, rp031-report-v2.md Table T6).

**For all rows above (rulings §190):** "In RP-031 arm C ran after arms A, B and D in every block, and the repeat samples C2 and var-A ran last. In R-2
and R-4 the low and high effort cells ran after the medium cells. A change at the provider over those hours cannot be told apart from a difference
between arms."

Per brief ("0" is a failed cell, "0.000" a song that met no scored attribute):

| Brief | R-2 low | R-2 high | R-3 | R-4 low | R-4 high | R-5 | R-6 |
|---|---|---|---|---|---|---|---|
| P001 | 1.000 | 0 | 0.800 | 1.000 | 1.000 | 0 | 0 |
| P002 | 0 | 1.000 | 1.000 | 0 | 1.000 | 1.000 | 1.000 |
| P003 | 0 | 0 | 0.600 | 1.000 | 1.000 | 1.000 | 1.000 |
| P004 | 0 | 0.000 | 1.000 | 0 | 0.000 | 1.000 | 1.000 |
| P005 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| P006 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| P007 | 0 | 1.000 | 0.000 | 0 | 1.000 | 1.000 | 1.000 |
| P008 | 1.000 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| P009 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| P010 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| P011 | 0 | 1.000 | 1.000 | 0 | 0.000 | 0 | 1.000 |
| P012 | 0 | 1.000 | 0.400 | 0 | 1.000 | 1.000 | 1.000 |
| P013 | 0 | 1.000 | 1.000 | 0 | 1.000 | 1.000 | 1.000 |
| P014 | 0.600 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0.400 |
| P015 | 0 | 1.000 | 1.000 | 0 | 0.000 | 1.000 | 1.000 |
| P016 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0 | n/a |
| P017 | 0 | 1.000 | 0 | 1.000 | 1.000 | 1.000 | n/a |
| P018 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0 | n/a |
| P019 | 0 | 0 | 1.000 | 0 | 1.000 | 0 | n/a |
| P020 | 1.000 | 1.000 | 1.000 | 1.000 | 0.800 | 1.000 | n/a |
| P021 | 0 | 0 | 1.000 | 1.000 | 0.333 | 0 | n/a |
| P022 | 0 | 0 | 1.000 | 0 | 1.000 | 0 | n/a |
| P023 | 0 | 1.000 | 1.000 | 0 | 1.000 | 0 | n/a |
| P024 | 0 | 1.000 | 1.000 | 0 | 1.000 | 0 | n/a |
| P025 | 0 | 0.000 | 0.000 | 1.000 | 0.000 | 0 | n/a |
| P026 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | n/a |
| P027 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | n/a |
| P028 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | n/a |
| P029 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | n/a |
| P030 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | n/a |

### 2.3 Other parts of the acceptance line

- **Checks:** 105 of 105 rows filled, all "pass" as recorded on 2026-12-10, each with its source, in
  [agents-1210b/rp193-supplement-report.md](agents-1210b/rp193-supplement-report.md) section 5. Notes stand beside R-1 K02, K05, K06 and K15, R-2 K15, R-3 K02, K06, K07
  and K08, and R-5 K09, K15 and D1. The weakest is R-5 K09: no re-hash at the block's own end was found, only one 5 s later.
- **Protocol:** sha256 0802454d...4205, unchanged since 943095e2f.
- **Spend:** 88.765016 USD billed and 88.974656 booked. The 0.209640 between them is two refused or lost requests. Summed again from the wire logs.
- **Statements:** no test, interval, p value or average over samples.
- **Open:** a read by someone who did not fill the report (task T012). No registered text defines the E57 row, the route's final songs or a test for these blocks, so none is given.

**Evidence line for the ledger:** "R-1 to R-6 reported descriptively: adherence medians and ranges (rp-paid-items.md section 2.2), 105 of 105 checks
with source, protocol sha256 unchanged, 88.765016 USD billed and 88.974656 booked; patches PP03 to PP05. Non-writer read owed."

## 3. RP-411: MIDI-lane plan stops and study T2 (open)

Work stopped before the recount ran to its end. `rp_midi_lane.py` stopped with an error on a result file that has no `final` part (a song whose plan
failed); it has given no number yet. The values below are copied from earlier reports and were **not** checked again here.

| Value | Denominator and build | Source |
|---|---|---|
| 99 songs, 32 plans stopped at the 8,192-token limit, 5 plans refused | 136 attempts, batches M0 to M4, frozen build, effort high | agents-1210b/b6-plan-token-failures.md section 1 |
| 26 of the 32 stops on five briefs | 35 attempts on these briefs; the other 15 briefs 6 of 101 | same, section 2 |
| T2 ran 24 of 96 planned rows, 6 of 24 blocks | unfrozen build 8555d5e46, "not evidence" | agents-1210b/t2-result/t2-analysis.md; rulings §55, §56 |
| T2, role tokens 400 minus 1500, share of failed tool loops: 0.451, 90% bootstrap 0.320 to 0.582 | 5 blocks | same, Table T2-T2 |
| T2, 4 minus 8 turns, loop-limit hits per song: 1.083, 0.500 to 1.833 | 6 blocks | same |
| T2 verdicts: neither tokens nor turns met its registered rule | mean share of failed loops at 1500 was 0.484 against at most 0.30; 11 songs against 12; approvals -0.083, -1.000 to 0.833 | same, Table T2-T3; rulings §55 |

Any paper text must carry the verdict row beside the two effects. **Left to do:** repair and run the script, find the denominator of the T1 figure +0.317,
write the patches for manuscript 6.4 (Slot K is empty there) and the technical report.

## 4. RP-031: what is left

| Part | State | Source |
|---|---|---|
| Registered analysis, tables T1 to T7, manuscript Slot G | done, checked by a second count | rulings §198 to §200; rp031-report-v2.md section 6 |
| Supplement blocks | done in section 2 above | - |
| Trace table, one row per filled number (tasks T007, T008, T013) | open in the version read here: the adherence cells have no rows yet | rp-031/fill-record.md section 4 |
| Second read of the adherence numbers (T010) | open: the sheet is empty. The review of §187 came before the adherence values | rp-031/fill-record.md section 5; rulings §187 |

**Evidence line for the ledger:** "Registered analysis filled and recounted (rulings §200, f3971dde4); trace rows for the adherence cells and a second read owed."
