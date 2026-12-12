# RP-339, RP-193, RP-411 and RP-031: what is done and what is open

Research, 2026-12-12 EST. Everything here describes exploratory runs. "Out" is the private results folder `MidiGenesis-out`, "tmp" is
`MidiGenesis-tmp`. Text for the papers is in [rp-paid-patches.tsv](rp-paid-patches.tsv); the papers were not edited.

| Item | State | Proposed ledger status |
|---|---|---|
| RP-339 | done when patches PP01 and PP02 are applied | passed |
| RP-193 | in work | - |
| RP-411 | in work | - |
| RP-031 | in work | - |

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
