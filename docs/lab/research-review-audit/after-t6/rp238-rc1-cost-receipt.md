# RP-238 RC1 cost-baseline receipt (MG-1010 AC06, post-X06)

Research, 2026-12-10 (EST). Written at `research/paper` f0f2188cb, uncommitted; the research lead commits it. Spec:
`specs/rp-238-mg-1010-ac06-rc1/spec.md`. **Outcome blind: no spend figure, spend ledger, cells file, lane-log result
field, MidiGenesis-out content, rulings file, run output or holdout path was read to write this file. The table is
filled after X06.**

**Ledger acceptance (verbatim)**: "Receipt with file sha256 per figure; 0 P-line or optimised-build values; non-writer
PASS".

**Engineering source.** R8F06-AC06 "Cost baseline" (`round8/integ:docs/lab/engineering/rounds/round8/round8-master-plan.md`
l.697), in words: after closeout, read the authorized RC1 spend and attempt summaries; give per-attempt and per-success
distributions with retries; use no new transport and do not touch the restricted holdout; treat a missing charge as
uncertain; evidence is source references and assumptions. steer.md 844e3741f §5 item 6 moves this criterion out of
MG-1010 to "a post-X06 research receipt" (CR-04; b146 M1).

**Predecessors**: X06 (research closeout recorded) and RP-192 (the RC1 closeout record, which gives the rows and
build ids).

**Fixed part and fill part.** Sections 1 to 5 are fixed at the research lead's commit of this file. After it they are
not edited; a change is a dated note in section 8, and the original text stays. Sections 6 and 7 are filled after X06.

## 1. Definitions

- **RC1 entry**: a row of the RP-192 closeout record that is an RC1 line (registered entries, supplement blocks and
  RC1 paid lines) on the RC1 frozen build. Rows RP-192 marks "not RC1, never pooled" are not RC1 entries.
- **Frozen build**: the build id RP-192 records for RC1 (the registered evidence build).
- **P-line value**: any figure from the post-RC1 lines P1-a, P1-b, P2, P3 or P5 (manuscript Section 6.4, as listed in
  RP-192's rows).
- **Optimised-build value**: any figure from a run on the optimised reserve build, or on any build id other than the
  frozen build.
- **Billed**: what the provider charged for the entry's requests, read from a released provider usage or billing
  export. No export covering the entry means billed is "uncertain".
- **Booked**: what the project's spend ledger recorded for the entry, as two figures: the worst-case booking at request
  time and the reconciled booking after correction, each from a released ledger file.
- **Attempt**: one request cycle of a cell. A rerun of the same cell on a later key after a spend refusal is attempt 2
  of the same cell. **Retry**: every attempt of a cell after its first (retries = attempts minus cells attempted).
  **Success**: an attempt whose cell is evaluable in RP-192's terms.
- **Released file**: a file made available under the per-entry release after X06, cited by path and sha256.
- **Never pooled**: no figure combines two entries. There is no cross-entry total, mean or median.
- **Non-writer PASS**: a reviewer who wrote no part of this receipt re-reads every figure from its cited file, checks
  the sha256, and writes PASS or the failing rows.

## 2. Sources

| Kind | Used for | Rule |
|---|---|---|
| Provider usage or billing export | billed | the only source of billed; cited by path and sha256 |
| Spend-ledger file | booked worst-case, booked reconciled | cited by path and sha256; ledger caps are not account balances |
| Attempt summary (RC1 run record) | attempts, retries, successes | cited by path and sha256; counts agree with RP-192's attempted and evaluable counts or the difference is noted |
| Price table | estimate column only | a token-based figure is labelled "estimate", cites the price table's path and sha256, and is never used as billed |

A figure with no cited file and hash is not written. A cited file whose sha256 differs when re-read makes the figure
void until it is re-read and re-cited.

## 3. Exclusions

- P1-a, P1-b, P2, P3 and P5: excluded by line name and build id; they have no row here.
- The optimised reserve build and any other non-frozen build id: excluded; checked per source file by its build id.
- RP-192 rows that are not RC1: excluded.
- A row whose build id RP-192 gives as "unknown": listed as "build unknown, not filled", with no figures.
- E43 and E63 (not run, holdout sealed): row "not run, no spend". The holdout is never opened.
- Entries with no paid requests: one row "no paid requests", no figures.

## 4. Figure rules

- USD at the precision of the source (6 decimals where the source is in micro-USD); no further rounding. A median of
  an even count is the mean of the two middle values, written to 6 decimals.
- Per entry: attempts, retries, successes; billed per attempt (count, minimum, median, maximum); billed per success
  (billed for the entry divided by successes; "not defined" when successes are 0); booked worst-case; booked
  reconciled; billed minus booked reconciled.
- Zero-token refusals: attempts with billed 0 and their worst-case booking, flagged "operational, not a study
  failure", reconciled booking beside it.
- Shared key in one period that cannot be split by entry: billed "uncertain: shared key", with key number and period;
  no split by estimate.
- Key-switch reruns: both attempts in the same row; the attempt-1 log is cited too.
- Never pooled: no totals, means or medians across rows. Account-level reconciliation belongs to RP-192.

## 5. Review rule

The reviewer is named with the date EST, wrote no part of sections 6 and 7, re-reads every figure from its file,
re-computes each sha256, and records PASS or the failing rows with reasons. A void figure (changed hash) fails its row.

## 6. Receipt table (partly filled 2026-12-12)

| Entry | Build id | Attempts | Retries | Successes | Billed per attempt (n, min, median, max) | Billed per success | Booked worst-case | Booked reconciled | Billed minus reconciled | Estimate (labelled) | Sources (path, sha256) | Notes |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | 3190b5597 | 79 | 1 | 28 | uncertain: no provider export | uncertain | not filled | 9.235848 | uncertain | 0.329852 per success; 0 of the total is worst-case booking | [1], [2] | [2]: 78 planned cells; the retry is C P001 after a usage refusal before dispatch (0 requests) |
| Supplement stage 2 | 3190b5597 | 432 | 0 | 142 | uncertain: no provider export | uncertain | not filled | 61.840040 | uncertain | 0.435493 per success; 0 of the total is worst-case booking | [1], [2] | [2]: 510 cells and 170 ok less stage 1's 78 and 28, which its tables repeat |
| R-1 | 3190b5597 | 90 | 0 | 0 | uncertain: no provider export | uncertain | not filled | 8.584376 | uncertain | not defined (0 successes) per success; 0.188600 of the total is worst-case booking | [1], [2] | one refused request (key 1 usage limit) is booked at worst case, not resent, kept as a failed cell |
| R-2 | 3190b5597 | 60 | 0 | 23 | uncertain: no provider export | uncertain | not filled | 6.619792 | uncertain | 0.287817 per success; 0 of the total is worst-case booking | [1], [2] | 9 earlier answers replayed, none resent |
| R-3 | 3190b5597 | 30 | 0 | 29 | uncertain: no provider export | uncertain | not filled | 16.867320 | uncertain | 0.581632 per success; 0.021040 of the total is worst-case booking | [1], [2] | one role request got HTTP 503; booked at worst case, not resent |
| R-4 | 3190b5597 | 60 | 0 | 49 | uncertain: no provider export | uncertain | not filled | 28.353344 | uncertain | 0.578640 per success; 0 of the total is worst-case booking | [1], [2] |  |
| R-5 | 3190b5597 | 300 | 0 | 43 | uncertain: no provider export | uncertain | not filled | 20.195320 | uncertain | 0.469659 per success; 0 of the total is worst-case booking | [1], [2] | cells are plans; 20 of 30 briefs have a valid plan |
| R-6 | 3190b5597 | 15 | 0 | 14 | uncertain: no provider export | uncertain | not filled | 8.354504 | uncertain | 0.596750 per success; 0 of the total is worst-case booking | [1], [2] |  |
| The 40 offline registered entries | 3190b5597 | no paid requests | | | | | | | | | [1] | listed in [2], Section 5.3 |
| E43, E63 | 3190b5597 | not run, no spend | | | | | | | | | [1] | not_run, holdout_sealed |

Reading the table: "attempts" are cells started, not requests (requests per line: 228, 1650, 179, 112, 676, 1124, 300,
331 in [2]). "Booked reconciled" is the wire-log total of the line: the price of the reported usage, plus the worst case
for the two requests with no reported usage. The figure per success in the estimate column is that total divided by the
successes, rounded to 6 decimals. Lines are never added or averaged here.

Sources (sha256 of the committed bytes, line ends LF):

- [1] `docs/lab/research-review-audit/xc08-10-checks.md` at bc21d1299, table "Per evidence line":
  4c6927f03a82580c4c85dc0f26c3693869dc8cc57a100855078b9a2619811f52
- [2] `docs/lab/paper/experiments.md` at d54c942d2, Sections 6.3 and 6.5:
  ac6e2262b0598af826f50c37f8ced35925e548de1148c1258eae38a36dc8f5e9

## 7. Review

Not yet reviewed. The reviewer re-reads every figure from [1] and [2] and must not be the writer of Section 6.

## 8. Deviation notes

1. 2026-12-12 (EST). The table was filled before RP-192's record is signed, because the owner ended the experiments and
   XC-08 and XC-09 are recorded. The row list comes from those two records, not from RP-192.
2. Figures are read from two committed check records, not from the run files. The wire logs are outside this repository
   and were not opened for this receipt. So three things stay open: the worst-case booking at request time, the cost
   per attempt (count, minimum, median, maximum), and the sha256 of each run file.
3. No provider billing export is in the records, so "billed" is uncertain under Section 2. The check record [1] uses
   the word "billed" for the price of reported usage; here that money is under "booked reconciled".
