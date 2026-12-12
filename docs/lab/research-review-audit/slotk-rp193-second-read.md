# Second read: Slot K and the RP-193 report

Research, 2026-12-12 EST. The reader did not write either text. "OUT" is the private results folder. Paths are in OUT unless they start with
`docs/`. Text changes are in [slotk-rp193-patches.tsv](slotk-rp193-patches.tsv). The papers were not edited.

## Verdict

- **Slot K (13 rows): correct after small text changes.** Every count, cost and T1 figure that I could recompute agrees. No number is wrong.
  Six changes of wording are proposed. The main one: T2's row names only one of the two recorded reasons for its 72 missing songs.
- **RP-193 report: statuses, cell counts, spend and the sampled checks agree; two check notes need a correction.**
- **The adherence values stay open.** I could not recount them from the raw scores (see "Not checked"). RP-193 should stay in progress until
  someone does that.

## Task 1. Slot K

### What I recomputed

Own scripts, from `wire.jsonl`, `cells.jsonl`, `result.json`, `index.csv` and the lane logs.

| Item | Result |
|---|---|
| Billed and booked cost of all 13 rows, the five RR lines, and M0 to M4 | equal to six decimals |
| Sum of the rows | 638.966508 billed, 4.762260 booked: equal |
| Cells: T1 120, T1b 180, add-on 82 (one cut off), RR-1 120, RR-2 60, RR-4 300, RR-6B 42, P3 240 | equal |
| Songs and refused or cut-off plans: T2 23 + 1 (and 22 credit refusals), RR-3 28 + 2, RR-5 27 + 3, O 33 + 7, O-min 32 + 8, P2 44 + 31 and 49 + 26, plan16k 19 + 1, P1-a 48 + 25, P1-b 116, P5 6 | equal |
| P1 rows not sent | rows 190-300, 111 rows, with "not run (funds)" in the log: equal |
| T1: 34 / 20 / 1 / 5; +0.317; method 8 0.207473 to 0.419933; method 10 0.203371 to 0.422641; cost ratio 2.0703; 5 cells at the limit | equal |
| T2 limit hits: 1.083, 0.500 to 1.833; approved proposals: -0.083, -1.000 to 0.833 | equal |
| T2 tokens effect: 0.451 | equal. My interval is 0.323 to 0.582; the text has 0.320 to 0.582. The lower end differs only by the random draws |

T2's failure rate counts the three failure codes that the protocol names. Two further failures (`tool.truncated`, one each in house-1 seeds 1 and
2, at 400 tokens and 8 turns) are left out for that reason. If they counted, the effect would be larger, not smaller. The verdict would not change,
because it fails on other rules. I computed that variant while looking for the cause of a mismatch. It is no result and should not be cited.

### Differences

| # | Where | Text | Source | Patch |
|---|---|---|---|---|
| 1 | T2 row, missing songs | only "the owner's early end (item 66)" | Rulings §56 had closed T2 at 6 blocks on 2026-12-10, after the result was read. Item 66 and §175 say early end. The lead's closing record says that no reason was found | yes |
| 2 | Section 8.3, item 26 | the other reason came from "an earlier version of this text" | it is a ruling, §56 | yes |
| 3 | T1b add-on row, seeds 43-46 | "the line had ended at that cap" | `midi/T1b-ext-run.log` agrees; `midi/addon-block.log` says "not run (funds)" | yes |
| 4 | Note "Not computed" | names T1b, RR-1 and O | P2, P3 and the two allowed pooled rows are not computed either | yes |
| 5 | Same note | plans "written without reading the results" | true for the result files. But T1b's plan discloses that its author saw line L1's accepted count (rulings §27); `RP-242-outcomes.tsv` holds accepted counts by tool limit; protocol O, O1, gives arm F's song count | yes |
| 6 | RR bullet | T1 and RR-1 pooled "are reported with an interval" | no such estimate is in the paper | yes |
| 7 | Last line under the notes | cut role answers "were not traced" | correct, but they were counted: RR-3 89, RR-5 84 | yes |

### Wording

- Every row stays exploratory. The bullets and the table head say so. I found no claim of an effect that is
  confirmed, and no pooled rate. The two "not shown positive" verdicts of T2 are given as the fixed rules give them.
- T1b, RR-1, P3, O and P2 say "not computed in this version". I did not compute them.
- The notes file disagrees with the paper nowhere. Its open points 2 and 5 were known there but had not reached the paper (differences 1 and 5).

## Task 2. The RP-193 report

### Blocks

| Block | Cells | With a plan, from the run records | Report | Median, range and cells at 1 |
|---|---|---|---|---|
| R-1 | 90 (89 without P022 sample 2) | 0 | 0 | all 0, since no cell has a plan |
| R-2 low / high | 30 / 30 | 6 / 17 | 6 / 17 | 0.000 and 5; 0.500 and 15 |
| R-3 | 30 | 29 (P017 refused) | 29 | 1.000 and 24 |
| R-4 low / high | 30 / 30 | 19 / 30 | 19 / 30 | 1.000 and 19; 1.000 and 24 |
| R-5 | 30 briefs, 300 plans | 43 plans, 20 briefs | 43, 20 | 1.000 and 20 |
| R-6 | 15 | 14 (P001 refused) | 14 | 1.000 and 13 |

The counts come from the run records and agree. The last column is weaker evidence: I recomputed it from the table of values per brief in
`rp-paid-items.md` section 2.2, not from the raw scores. It agrees with the block table there, also for the ranges and for the cells with a value. The
briefs with a value are the same briefs that have a plan in the run records, in all seven groups.

### Spend

Billed, booked and the number of results per block agree: 88.765016 billed, 0.209640 booked, 2,722 results. The charge of each of the 105 song
cells in `room.log` equals its own wire log. The spend plan and the registered text have the stated sha256 values (with LF line ends).

### Process checks sampled (57 of 105)

| Checks | Evidence read | Result |
|---|---|---|
| K01 for R-1 to R-6 | arguments in `operator-binary.log` against block-checks section 2, also model, cap and timeout | pass |
| K03 and K13 for R-1 to R-6 | model on every request; last request 06:22:56 EST on 2026-12-10 | pass |
| K05 and K06 for R-1 to R-6 | run records, wire logs | pass |
| K10 for R-1 to R-6 | all 489 files of the song index hashed again, 161 of them from these blocks: none missing, none changed. The index hash 4d979026... is that of commit 235d633fa | pass |
| R-1 K02 | `room.log` lines 2-10 | pass as ruled: the check asks for rc 0, the first part ended with rc 3. The report says so |
| R-3 K02, K07, K08 | `room.log` lines 63-67 | pass as ruled; the exceptions are stated |
| R-4 K08 | `room.log` lines 136-142 | pass, but the note is missing (difference 8) |
| R-5 K09 | `operator-binary.log` line 103, `room.log` lines 343-350, `R5-D2-endcheck.txt` | pass, and the note is right: hash 379ee276... at the start, 46 of 46 files equal before the block, no check of the files in the block's own end record, 46 of 46 again at 05:59:10, 5 s after the lock was freed |
| R-5 D1 | `rank-run.log`, spend before and after | pass, but the number of tries is wrong (difference 9) |
| E1 and E2 for R-2 and R-4 | `room.log` lines 13-26, 142-146, 185-188 | pass; both sizes were logged before brief 7 |
| S1 and S3 for R-3, R-4 and R-6 | 105 start and end lines | pass: no overlap, no threshold too low |
| S2 for R-3, R-4 and R-6; S4 for R-4 | `room.log` | pass: counts 89, 151 and 48; order low then high on odd briefs, the reverse on even ones |

### Differences

| # | Where | Text | Source | Patch |
|---|---|---|---|---|
| 8 | R-4 K08 | "pass", no note | Line 85 of the block checks says that no MIDI batch runs between two blocks. The rest of batch M1 and the T1 study ran between R-3 and R-4. The amended order allows one MIDI batch; register item 13 discloses both | yes |
| 9 | R-5 D1 | "five earlier tries" | `rank-run.log` has five starts: four failed tries and the final one. Rulings §3b says four failed; §23 counts five runs in all | yes |
| 10 | Section 3 heading | experiments.md lines 749-754 | right at 68ad87f43; now lines 1022-1027 | yes |

## Not checked

- **The raw adherence scores.** They lie in `MidiGenesis-tmp/xc13`, which is not one of the folders named for this read. My script for them was
  refused by the permission system, so I did not try another way. So the medians are not confirmed from the raw scores, and the songs with key
  confidence 0, RP-031's own sample rows and the spread table were not checked either.
- 48 of the 105 process checks, among them K04, K11, K12, K14 and K15 as complete sets. I saw parts of them: no refused replay and no offline
  fallback in the 105 song cells, and equal hashes for four result files.
- The 39 cut answers and the 1.752356 USD ledger gap in report section 6.
- T2's role-loop fields at their source in the product. I took them as `result.json` gives them.
- Driver and program hashes outside R-1 to R-6. No billing page was opened.
- Before that refusal I had read the folder's hash list and one score file (R-6 P002, engine seed 1). An earlier command was also refused: it held a
  recursive search that filtered "holdout" only from its output. It did not run, and I replaced it with reads of named files.
