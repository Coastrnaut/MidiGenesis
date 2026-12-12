# XC-23 and XC-24: verification record (research, 2026-12-12)

Covers the run-condition disclosure lines (XC-23, with XC-36 and XC-37) and the candidate-study costs (XC-24). Nothing
was sent, built, tested or run. No holdout path was opened, listed, searched or hashed. No prompt, answer or result text
is here. Times are EST.

Short names: EXP = `docs/lab/paper/experiments.md`; RPT = `docs/lab/paper/v2/rp031-report-v2.md`
(fill-record deviation 003; rulings §180); DISC =
`rc1-disclosure-register.md`; SPEND = `rc1-supplement-spend-plan.md`; OUT = `C:/GIT/MidiGenesis-out` (read only); op.log =
`OUT/rc1/offline/operator.log`; DEV n = deviations.md item n (branch closeout/records, 2932ea03a).

## 1. XC-23: one row per disclosure line

"Fits" says whether the committed words match what happened. "With note" means the text is unchanged and a dated note
beside it gives the true facts. Each placed line appears once across EXP and RPT (checked by script, section 4).

### 1.1 Placed

| Text id | Committed in | Placed | Applies | Fits | Evidence |
|---|---|---|---|---|---|
| QW1 quiet window | DISC "Offline RC1 start condition", last sentence from "Superseded start condition" (613836556) | EXP 5.4 | yes | with note | op.log:114, 132-153; DEV 65; rulings §37, §166, §171 |
| K-QW cut counts | DISC 1.2, K-QW | EXP 5.4, under QW1 | yes | yes: E41 0, E49 0 | `exclusions` in E41-r2 and E49-r2 result.json; E49 `timeouts` 0 |
| OX1 execution root | DISC 28a1a91db | EXP 5.4.1 | yes | with note (superseded by OX5) | op.log:12, 14 |
| OX2 eight refusals | DISC 28a1a91db | EXP 5.4.1 | yes | with note (E15) | op.log:1-10 |
| OX3 rc 0 correction | DISC 28a1a91db | EXP 5.4.1 | yes | yes | op.log:10 |
| OX4 record source | DISC 3be1cd888 | EXP 5.4.1 | yes | yes | DISC; xc07-provenance.tsv |
| OX5 root at 3b30d4a9b | DISC a56c25158 | EXP 5.4.1 | yes | with note (E15-r4, E39-r3) | the "pre: run-root HEAD" lines of op.log; DEV 65, 69 |
| OX5a CRLF record | DISC 201714302 | EXP 5.4.1 | yes | yes | the same lines (disk 053d6c96, folded 43dd397e) |
| I22 paid line at start only | DISC item 22 | EXP 5.4.1 | yes | with note | section 3 below |
| I41 repeated field | DISC item 41 | EXP 5.4.1 | yes | with note | op.log:19-110 |
| I54 outcome field seen | DISC item 54 | EXP 5.4.1 | second sentence only | with note | rulings §53 |
| I36 E52 not_run | DISC item 36 | EXP 5.4.1 | yes | yes | DEV 67; op.log:37-41 |
| I42 E31 | DISC item 42 | EXP 5.4.1 | yes | yes | op.log:35; rulings §42 |
| I57 E44 not_run | DISC item 57 | EXP 5.4.1 | yes | with note (two timeouts, cause not established) | DEV 49; op.log:67; rulings §79 |
| SU1 extra samples | SPEND 2.2 (943095e2f) | EXP 6.5 | yes | with note (R-6: first 15 briefs in fixed order) | SPEND section 3, rank 6; block-checks fit log |
| SU2 effort | SPEND 2.3 (943095e2f) | EXP 6.5 | yes | yes | EXP 6.5 tables |
| RP2 wrappers | DISC runner provenance, line 2 | EXP 6.5 | yes | with note (placeholders filled; R-5 end) | DISC item 24; both operator-binary.log files; rc1-supp/room.log |
| I12 R-3 stop | DISC item 12 | EXP 6.5 | yes | yes | rc1-supp/room.log:97-99 |
| I17 D1 rank | DISC item 17 | EXP 6.5 | yes | yes | rulings §3b |
| I55 status values seen | DISC item 55 | EXP 6.5 | yes | yes | rulings §65 |
| ML2 unfrozen build | DISC "Spending outside", line 2 (12cb97f8d) | EXP 6.6 | yes | with note (more than one change; three unfrozen builds; no hash lines for stages 1 and 2) | `git log 3190b5597..8555d5e46`; closing records 1b; xc08-10-checks.md |
| RP1 stages 1 and 2 | DISC runner provenance, line 1 | RPT 3 | yes | yes | OUT/rp031: stage1/05-window-manifest.txt, binroot-rehash-20261209T2103.txt and -T2218.txt, each 46 of 46 sha256 equal to the manifest at cddd8b152; stage2/room.log:100 |
| I56b truncated role answers | DISC item 56, update of 2026-12-11 | RPT 6, under T7, with both counts defined | yes | with note (the narrower count is not a count of losses) | wire logs of C, C2, R-3, R-4, R-6 |
| Deviation item 42 (XC-36) | deviations.md, 74acb434b | EXP 5.1, in each of the 11 rows and under the table | yes | yes | the 11 entries; op.log:29 |

### 1.2 Not applicable

| Text id | Where kept | Reason |
|---|---|---|
| ML1 research share spent on MIDI batches (12cb97f8d) | EXP 6.6, with its note | It did not happen. The MIDI operator log has 381 hashed calls and all name the engineering share; T2 used the reserve share. Research's room went to RR, P3 and RND. |
| QW1, first last sentence ("All offline entries started after the last paid line ended.") | DISC only | Replaced by the owner's later direction before any entry ran (DISC "Superseded start condition"). |
| Addition to OX5 suggested in DISC item 19 (E15-r3 "timed out under load") | DISC only | Wrong in fact. The cause was the zip64 bundle write failure (DEV 65, 69; rulings §172). |
| I56, first wording (offline generator replaced the part) | DISC only | Replaced by the narrower line I56b (DISC item 56, update of 2026-12-11). |
| I35 Newcombe method label | DISC only | It says itself that no RC1 registered entry uses the method. It belongs to the T1 study. |
| I27, I43, I45, I46, I53 (T1, T1b, T2, RR and O studies) | DISC only | They cover exploratory studies after RC1, not an RC1 entry or block. They belong in those studies' own reports. |
| E26 sentence (DISC section 2) | DISC and the fill sheets | E26 never ran, so there is no bundle to describe. Its reason (DEV 54, rulings §98) is in EXP 5.3.1. |

The other 41 entry sentences of DISC section 2 are measurement caveats, not run conditions. They sit in the fill sheets
(DISC section 6) and belong to XC-14. They were not copied here.

### 1.3 Outside this step's files

- The operator record (op.log) and the K-QW fill sheets also have a place for QW1. Research may not write op.log, and the
  fill sheets belong to XC-14. Both can point to EXP 5.4.
- `paper/v2/rp031-report.md` is the old skeleton. Text written there on 2026-12-12 moved to RPT, and the file is back to
  its content at 80cbdef5a (no difference in `git diff`). No T1-T8 cell of RPT was changed.

### 1.4 Entries without a result (EXP 5.3.1)

| Entry | Status | Evidence |
|---|---|---|
| E15 | not run | DEV 65, 69; rulings §172 |
| E26 | not run | DEV 54; rulings §98 |
| E32 | not run | DEV 46; E32-r2 summary.json |
| E44 | not run | DEV 49; op.log:67; rulings §79, §180 |
| E52 | not run | DEV 67; rulings §38 |
| E46 | not estimable | E46-r2 result.json; bench-census-1.json and -2.json, 35 failed stages each, all at 16 tracks |

## 2. XC-24: cost per unit

### 2.1 Where the numbers are

- RPT section 7: per-cell table and the attempted / valid / failed / refused table, with total, numerator and divisors.
- `docs/lab/paper/candidate-studies.md` section 1.1.1: the same numbers against CS-1 to CS-11, or "no RC1 measure".
- The step text names "T7" of RPT. T7 there is the per-brief adherence table; the cost table is section 7. Costs went to
  section 7, and T7's cells stay for XC-13.

### 2.2 Method

1. Read every `result` event and sum `charged_usd` with Python `decimal` (no floats). Billed means `usage_reported` true.
   All A, B, C, D, C2 and var-A results are billed; none is booked without usage.
2. Match each dispatch to its cell. A, B, D and var-A go through the checkpoint dispatch order; C and C2 have one folder
   per song. Each cell's sum equals the cost in its record, with 0 mismatches.
3. Count attempted = cells with at least one dispatch, then valid, failed and refused from the cell record.
4. Per attempted = total / attempted. Per valid = total / valid. Both use the whole total, so failed cells are paid for
   in the second number. A script recomputed each quotient in the RPT table from its printed numerator and divisor.
5. Another reading is the mean cost of the valid cells alone: A 0.106594 (1.385716 / 13), C 0.593468 (16.617108 / 28),
   D plan 0.062803 (3.705400 / 59), D brief 0.672207 (15.460760 / 23), C2 0.597345 (15.530964 / 26), var-A 0.109782
   (4.830412 / 44). It leaves out the money spent on failures, so it is not used as the cost per valid unit.

### 2.3 Supplement, context only

| Block | attempted | valid | failed | refused | total USD | per attempted | per valid |
|---|---|---|---|---|---|---|---|
| R-1 (arm B, seeds 2-4) | 90 | 0 | 89 | 1 | 8.584376 | 0.095382 | none |
| R-2 low (arm A) | 30 | 6 | 24 | 0 | 2.529672 | 0.084322 | 0.421612 |
| R-2 high (arm A) | 30 | 17 | 13 | 0 | 4.090120 | 0.136337 | 0.240595 |
| R-3 (arm C) | 30 | 29 | 1 | 0 | 16.867320 | 0.562244 | 0.581632 |
| R-4 low (arm C) | 30 | 19 | 11 | 0 | 9.113324 | 0.303777 | 0.479649 |
| R-4 high (arm C) | 30 | 30 | 0 | 0 | 19.240020 | 0.641334 | 0.641334 |
| R-5 (arm D, plans) | 300 | 43 | 257 | 0 | 20.195320 | 0.067318 | 0.469659 |
| R-6 (arm C) | 15 | 14 | 1 | 0 | 8.354504 | 0.556967 | 0.596750 |

Sum 88.974656. The R-1 total includes 0.188600 booked, not billed, for the refused cell; the billed part is 8.395776 over
89 cells = 0.094335, the figure used in candidate-studies.md. R-3 includes 0.021040 booked, not billed. MIDI-lane spend is
kept apart: 566.668640 USD billed, not evidence.

### 2.4 Files used

- Stage 1: `OUT/rp031/stage1/{02-ab,03-d,04-c-P001..P006}/wire.jsonl`.
- Stage 2: `OUT/rp031/stage2/{b2..b5-ab,b2..b5-d,c-P007..P030,c2-P001..P030,var-a}/wire.jsonl`.
- Supplement: `OUT/rc1-supp/{R1-B2B4,R2-A-low,R2-A-high-n6,R2-A-high,R3-C3-*,R4-Clow-*,R4-Chigh-*,R5-D2,R6-C4-*}/wire.jsonl`.
- A `wire*.jsonl` search of OUT, with every holdout folder pruned, found 924 wire.jsonl, 2 wire-claude.jsonl and 2
  wire-qwen.jsonl. The two wire-claude.jsonl files are the X38 regeneration run and its evidence copy. They count in the
  lane totals (section 4), not in these arms. No stage or supplement folder has a file with another name.

## 3. Paid requests sent during each offline entry (DISC items 22 and 41)

Counted from the dispatch times in the wire logs, against each entry's start and end in op.log. The number is dispatches
in the window. "none" means no dispatch began in it; a request already in flight is not shown. "MIDI" marks lines that are
not evidence. The eight refused starts at 21:09 on 2026-12-09 fell in RP-031 stage 2 and ran nothing.

| Run folder | Window (EST) | Paid lines (dispatches) |
|---|---|---|
| E15-r2 | 12-09 21:37:35 - 21:37:38 | none |
| E15-r3 | 12-09 21:44:23 - 01:00:26 | MIDI M0 (49), MIDI M1 (46), MIDI M1c-1 (23), MIDI M1c-2 (69), MIDI M1c-3 (3), MIDI M1c-4 (43), MIDI M1c-5 (22), MIDI M1c-6 (68), MIDI M1c-7 (44), R1 (179), R2 (112), R3 (676), RP-031 stage2 (110) |
| E32-r2 | 12-10 01:00:27 - 01:07:50 | MIDI M1c-7 (22), MIDI M1c-8 (25) |
| E08-r2 | 12-10 08:51:35 - 09:13:31 | MIDI M4 (167) |
| E03-r2 | 12-10 09:13:31 - 09:43:01 | MIDI M4 (256) |
| E31-r2 | 12-10 09:43:02 - 09:52:57 | MIDI M4 (25), MIDI T1b-L1 (31) |
| E52-r2 | 12-10 09:52:58 - 11:29:54 | MIDI T1b-L1 (122), MIDI T2 (416) |
| E17-r2 | 12-10 11:30:22 - 11:37:14 | MIDI T2 (81) |
| E42-r2 | 12-10 11:37:15 - 11:37:42 | MIDI T2 (1) |
| E02-r2 | 12-10 11:37:42 - 11:43:59 | MIDI T2 (67) |
| E44-r2 | 12-10 11:44:00 - 12:03:33 | MIDI M6a (22), MIDI M6b (92), MIDI T2 (67) |
| E51-r2 | 12-10 12:11:52 - 12:22:32 | MIDI M6b (77) |
| E50-r2 | 12-10 12:22:32 - 12:34:59 | MIDI M6b (130) |
| E05-r2 | 12-10 12:35:00 - 12:37:46 | MIDI M6b (23) |
| E48-r2 | 12-10 12:37:47 - 12:41:04 | MIDI O (30) |
| E57-r2 | 12-10 12:41:05 - 12:41:08 | none |
| E10-r2 | 12-10 12:41:09 - 12:42:10 | MIDI O (5) |
| E13-r2 | 12-10 13:21:12 - 13:21:14 | none |
| E01-r2 | 12-10 13:21:14 - 13:27:03 | MIDI O (18), RR-1 (30) |
| E64-r2 | 12-10 13:27:03 - 13:29:13 | MIDI O (16), RR-1 (10) |
| E14-r2 | 12-10 13:29:13 - 13:29:15 | RR-1 (1) |
| E60-r2 | 12-10 13:29:16 - 13:30:04 | MIDI O (6), RR-1 (5) |
| E59-r2 | 12-10 13:30:04 - 13:31:28 | MIDI O (7), RR-1 (9) |
| E47-r2 | 12-10 13:31:28 - 13:32:24 | MIDI O (1), RR-1 (6) |
| E36-r2 | 12-10 13:32:25 - 13:32:32 | MIDI O (2), RR-1 (1) |
| E58-r2 | 12-10 13:32:32 - 13:32:35 | MIDI O (1) |
| E34-r2 | 12-10 13:32:36 - 13:32:39 | none |
| E56-r2 | 12-10 13:32:40 - 13:32:42 | MIDI O (1), RR-1 (1) |
| E09-r2 | 12-10 13:32:43 - 13:35:26 | MIDI O (27), RR-1 (11) |
| E07-r2 | 12-10 13:35:26 - 13:36:09 | RR-1 (2) |
| E65-r2 | 12-10 13:36:09 - 13:40:42 | MIDI O (10), RR-1 (28) |
| E11-r2 | 12-10 13:40:42 - 13:41:53 | MIDI O (13), RR-1 (6) |
| E35-r2 | 12-10 13:41:54 - 13:41:57 | RR-1 (1) |
| E39-r2 | 12-10 13:41:58 - 15:06:30 | MIDI O (640), MIDI P1 (221), MIDI T1b-L2 (167), RR-1 (104) |
| E04-r2 | 12-11 09:22:10 - 09:31:55 | MIDI P1 (81), P3-34 (52) |
| E15-r4 | 12-12 00:36:52 - 03:17:48 | none |
| E06-r2 | 12-12 03:17:50 - 03:41:06 | none |
| E29-r2 | 12-12 03:41:07 - 04:13:21 | none |
| E41-r2 | 12-12 04:13:23 - 04:14:32 | none |
| E46-r2 | 12-12 04:14:34 - 04:54:53 | none |
| E49-r2 | 12-12 04:54:55 - 04:55:49 | none |
| E39-r3 | 12-12 04:56:08 - 04:56:12 | none |

## 4. Checks

- **Verbatim and once.** A script compared each quoted line with its source, with white space folded, and counted it in
  EXP and RPT together. All 22 lines and QW1 were found once each. The deviation item 42 note is a
  summary, not a quoted line.
- **Wire total.** The same reader gives billed 934.212748, booked 5.109150 and wire 939.321898 USD over all lanes
  (reserve-build and evidence copies left out or counted once), equal to rulings §177.

## 5. Items after the rulings of 2026-12-12 (§180)

| # | Item | State |
|---|---|---|
| 1 | QW1 wording | Closed: committed line and dated note stay. |
| 2 | Number of agents in the quiet window | No record was found. The log field is a constant 6. No claim is made (EXP 5.4.1, I41). |
| 3 | "Research quiet" message (XC-01) | No record was found. No claim is made (EXP 5.4). |
| 4 | OX1, OX2 and OX5 wording | Closed: committed lines and dated notes stay. |
| 5 | RP1 re-hash records | Closed: my first note was wrong. Both records exist, 46 of 46 equal. |
| 6 | Re-hash at the end of R-5 | No record was found in OUT/rc1-supp, R5-D2-endcheck.txt included. No claim is made (EXP 6.5, RP2). |
| 7 | ML1 | Closed: not applicable. |
| 8 | ML2 | Closed: the facts are in the note. |
| 9 | SU1 and R-6 | Closed: the note gives how the briefs were chosen, with its source. The plan gives no reason for 15. |
| 10 | I57 and E44 | Closed: two timeouts, the second without load, cause not established. |
| 11 | Truncation counts | Closed: both are defined under T7; the wider one is the headline. |
| 12 | Report file | Closed: RPT is v2. |
| 13 | Entries without a result | Closed: EXP 5.3.1. |
| 14 | Arm R and the T1-T8 cells | Open, XC-13. The status text at the top of RPT still says every table is empty; XC-13 updates it. |
| 15 | Use of these lines in the manuscript and technical report | Open, their owners. |
