# Slot K and the E47 pair count: sources and open points

Research, 2026-12-12 EST. Read-only work from stored files. Nothing was sent, built or run except small counting scripts.
Every search left out paths with "holdout" in the name. OUT = `C:/GIT/MidiGenesis-out` (working tree on 2026-12-12).

## Task 2. E47: why 283 pairs and not 288

Plan: 24 songs x 6 fault classes x 2 sizes = 288 pairs. Source of the count: the `status` and `reason` fields in
OUT `rc1/offline/E47-r2/E-47/recorded/call-0002.json` to `call-0025.json` (one file per song).

- 283 pairs have status `scored`. 5 have status `skipped`, all with reason `no_eligible_window`: the song had no place where
  that fault could be planted.
- main-13 (call-0014): leap_insertion, size 2. main-14 (call-0015): leap_insertion, size 2. main-15 (call-0016):
  leap_insertion, size 2, and register_collision, sizes 2 and 8.
- `result.json` agrees: `pairs` is 11, 11 and 9 for these three songs and 12 for the other songs.
- All 24 songs still enter the primary. These three use the mean of fewer pairs. `raw.json`, `steps.json` and `deviations.md`
  do not mention the skipped pairs; `result.md` says "Exclusions: 0", which counts songs, not pairs.
- The same sentence is now in the manuscript table row and in technical report Section 7.1. The technical report's
  "288 pairs" now reads "288 pairs planned, 283 scored".

## Task 1. Slot K: what each protocol defines

Order of work: I read the protocols first and the values second. But this table was written into the notes only after the
values had been read, not before as the brief asked. No estimate was chosen or dropped because of a value.

| Study | Protocol | Unit | Primary |
|---|---|---|---|
| T1 | `midi-lane-studies-protocol.md` section 2, A1, A2 | cell; pair = prompt and seed (60) | accepted plans, tools minus direct, 90% paired Newcombe interval |
| T1b | `t1b-protocol.md` sections 3, 5, 6 | cell; pair = prompt, seed, effort (60 medium, 30 high) | accepted plans, limit 12 minus 6, medium pairs, 90% interval |
| T1b add-on | rulings §108, §122; item 59 | as T1b, seeds 41-46 | none of its own; one labelled pooled row allowed |
| T2 | `midi-lane-studies-protocol.md` section 3, A3-A8 | song; block = 4 songs (24) | role-loop failure rate per song; three effects with 90% bootstrap intervals |
| RR | `rr-replication-protocol.md` sections 3, 4, C2 | cell; pair = prompt and seed (RR-1) | RR-1 only: as T1, lower limit above 0. RR-2 to RR-5: descriptive |
| RR add-on lines | rulings §108, §122 | cell | none |
| P3 | `surplus-options/p3-rr-more-seeds.md` | cell, 60 per seed | RR's analysis, reported beside RR |
| O, O-min | `../engineering/runs/o-protocol.md` section 5, O1-O8 | song; pair = brief and seed (40) | completed songs, O minus F, 90% interval; O against O-min is a separate pilot estimate |
| P2 | `../engineering/runs/p2-protocol.md` | song; 75 pairs | O's method for O against O-min, within P2 |
| plan16k | rulings §1, §27 | song, 20 briefs at seed 8 | none |
| P1 | `../engineering/runs/p1-protocol.md`; rulings §104 | song; 12 batches of 25 briefs (300) | none; two segments, never one rate |
| P5 | `../engineering/runs/p5-protocol.md` | song (6) and one API probe | none |
| H1 | not registered (items 64-66; closing records, section 1d) | - | none |

## Source per number

Files below are in OUT unless they start with `docs/`. "Closeouts" = `lanes/exploratory-closeouts.md`.

**Cost.** I added up the wire logs (`wire.jsonl`) again by the rule of rulings §163, counting each request id once. Every figure
equals the closeouts or `xc08-10-checks.md`. Exact values, billed / booked:

| Row | Billed | Booked | Folders |
|---|---|---|---|
| T1 | 27.879192 | 0 | `midi/T1-s2`, `midi/T1-s3` |
| T1b L1-L6 | 74.560312 | 0 | `midi/T1b-L1` to `T1b-L6` |
| T1b add-on | 27.879344 | 0 | `midi/T1b-ext` |
| T2 | 19.329912 | 4.204130 | `midi/T2` |
| RR-1 to RR-5 | 87.181428 (27.206496, 5.523324, 17.056192, 20.707780, 16.687636) | 0 | `rc1-supp/RR`; per line from the closeouts |
| RR-6B | 4.035544 | 0 | `rc1-supp/RRX/RR-6B` |
| P3 | 57.302548 | 0.439325 | `rc1-supp/RRX/P3-33`, `-33-e2`, `-34`, `-34-r2`, `-35`, `-36` |
| O and O-min | 48.677600 | 0 | `midi/O` |
| P2 | 76.153100 | 0 | `midi/O-ext` |
| plan16k | 13.598892 (0.619196 + 12.979696) | 0 | `midi/M6a`, `midi/M6b` |
| P1-a | 58.435372 | 0 | `midi-production/P1/index.csv`, rows 1-73 |
| P1-b | 140.131636 (139.146768 in index.csv + 0.984868 for row 175 attempt 1) | 0.118805 | same, rows 74-189; item 64, addendum 5 |
| P5 | 3.801628 | 0 | `midi-production/P5` |
| M0 to M4 (sentence only) | 76.221652 | 0 | `midi/M0`, `M1`, `M1c-1` to `M1c-10`, `M2`, `M3`, `M4` |

Check: T1, T1b, add-on, plan16k and M0-M4 sum to 220.139392, the engineering share in `xc08-10-checks.md`. P1 sums to
198.567008, the P1 share. O, P2 and P5 sum to 128.632328, the optimised share. T2 equals the reserve share.

**Units.**
- T1, T1b, add-on, RR-1, RR-2, RR-4, RR-6B, P3: number of distinct cells in each line's `cells.jsonl`. P3 seeds 33 and 34
  are read from `P3-33-e2` and `P3-34-r2`, which hold all 60 cells of their seed. The cut-off cell (P022, seed 42), the 8 and 18 cells not
  sent, and the reasons: closeouts section 1a; `midi/addon-block.log`; item 64, addendum 7 and its correction.
- T2: `docs/lab/research-review-audit/agents-1210b/t2-result/t2-analysis.md` (tables T2-T1, T2-T2, T2-T3); 46 `result.json` files: 23
  songs, 1 plan stopped by `provider.max_tokens`, 22 credit refusals (attempt 1). Launch range: rulings §56 and `midi/T2-run.log:200`.
- RR-3 and RR-5 (28 and 27 songs; 2 and 3 refused plans), O (33, 32), P2 (44, 49), plan16k (19 and 1), P5 (6): `plan.status`,
  `plan.failure_code` and `final.committed` in each `result.json`. Equal to the closeouts where those cover the lane.
- Plans cut off: O 3 + 4 and O-min 5 + 3 (`provider.max_tokens` + `response.truncated`); P2 O 20 + 11, O-min 19 + 7; P1-a 15 + 10.
- P1: 189 rows in `index.csv`, rc 0 in 48 and 116, rc 3 in 25 and 0. The limit per row: send lines of `P1-run.log` (first
  16,384 row is 74). Rows from 190 not run: `P1-run.log:775`. 300 briefs: `p1-protocol.md`, batches 01-12.
- plan16k's refused dry run: `midi/M5a-run.log`. P5's probe: `P5-run.log:27` and `p5-protocol.md` section 2.

**Estimates.**
- T1: `t1-report.md` (method 10 interval 0.203371 to 0.422641; method 8 0.207473 to 0.419933). I recomputed the counts (34, 20, 1, 5)
  and both intervals from the two `cells.jsonl` files: equal. Verdict and cost ratio 2.07: the same report.
- T2: `t2-analysis.md`, as ruled in rulings §55. Copied, not recomputed.

## Open points

*Update 2026-12-13:* T1b, RR-1, P3 and the pooled T1 + RR-1 row (rulings §245, §246) and O and P2 (§247, §248) are now computed. Items 1 and 2 describe the state before.

1. **Primaries not computed:** T1b, RR-1 (with the pooled T1 + RR-1 row), O against F, O against O-min, P2 within-lane, and P3. The plans are
   `agents-1210b/b95/*.md` and the code for T1b and RR-1 is `agents-1210b/b31/paired_analysis.py`. I found no output of
   them in the repository folders I could search or in OUT (file names with analysis, paired, verdict or rows). The
   closeouts name the plans but give no result. I did not run them, as the brief says. If the paper is to cite these studies as
   design input, these analyses are owed.
2. **Part of the T1b outcome has been seen.** `docs/lab/paper/findings/RP-242-outcomes.tsv` row 3 gives accepted counts by tool limit
   (for limit 12, 119 of 120), and rulings §27 gives L1's count. They are not the registered paired estimate, so they are not in Slot K.
   Whoever runs the T1b analysis should disclose this.
3. **RR-2 to RR-5 and P3 arm samples are not scored.** That needs offline realisation at engine seeds 1-5 by a product binary.
4. **The one pooled O + P2 row** is "not computed (settings differ: driver; effort unknown for P2)" in the closeouts. But P2's
   protocol gives `--effort high` in its command, as O does. The reason should be checked again.
5. **T2's missing blocks have two reasons on record.** Rulings §56 closed T2 at 6 blocks because more would be an extension made after
   seeing the result. Rulings §175 and item 66 say "owner end". Slot K gives the launch range and the recorded reason.
   The lead's closing record says that no reason was found for blocks 7-24; §56 was one.
6. **T2's stopped plan.** Rulings §55 calls it "a refused plan". The result file says `provider_failed`, `provider.max_tokens`. Slot K
   says "cut off at the output limit".
7. **O's production batches** (protocol O, O2 and O3) were never started. I found no recorded reason; rulings §61 (line 1241) only says they
   needed their own driver and note first.
8. **Cells planned for P3 seeds 37-38, T1b seeds 43-46 and RR-7C, RR-8D, RR-9C** are not given in the lane records, so no number is given.
9. **Cut role answers.** The old text said that they "were not counted". The closeouts do count answers that stopped at the limit (RR-3 89,
   RR-5 84, O 15, P2 59). What nobody did is trace which role answers were lost. The Slot K sentence now says that. Section 8.2,
   item 19 ("nothing was counted") is unchanged and should get the same correction.
10. **Ledger gaps** for keys 2 to 5 stay "unreconciled" in the closing records. Slot K uses the wire logs only.

## Where I looked beyond the brief

- The cost check also read the wire logs of the RC1 supplement lines (R-1 to R-6) and of batches M0 to M4, and file names in OUT
  `evidence/` were listed once. These are outside the named study folders. The listings left out "holdout" paths, and no such
  path was opened.
- The O, P1, P2 and P5 protocols were read in `docs/lab/engineering/runs/`, where the closeouts point, not in
  `engineering/protocol/`.
- `closing-records-2026-12-12.md` and deviations item 66 were read from `main`; they are not on this branch.

## Not checked

- Driver, wrapper and binary hashes; run times; per-cell costs. These stay with the closeouts.
- The frozen-build batch M3 as arm F: only its 40 results and its cost were read. Its count of songs is left out of Slot K so that
  nobody reads it as the O against F estimate.
- T2's effects and the bootstrap were not recomputed. The T1b, RR, O, P2 and P3 outcome fields were not tabulated by arm
  beyond the O and P2 song counts that the closeouts already had.
- No billing page of the provider was opened. No brief, prompt, answer or metric was read.
- This file's author also filled the table. A check by someone else is owed.
