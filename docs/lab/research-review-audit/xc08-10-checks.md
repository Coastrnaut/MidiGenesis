# XC-08, XC-09 and XC-10: verification record (research, 2026-12-12)

Read-only check of the X06 closeout steps XC-08 (spend), XC-09 (run inventory) and XC-10 (custody at the end), against
the lead's closing records (main, `docs/lab/paper/v2/closing-records-2026-12-12.md`), rulings §174 and §175, and the
run folders in `C:/GIT/MidiGenesis-out` (working tree; "OUT" below). Nothing was sent, built, tested or run: no
`real_validation`, `spend-total`, `studio` or `mg_evidence`, no build token. Every `find` pruned paths containing
"holdout"; no holdout path was opened, listed, searched or hashed. Only ids, counts, hashes and money appear here.

## XC-08: spend record

Method: every `wire.jsonl` under OUT (pruned find, 962 files) plus the two MG-375 accidental-run logs in
`C:/GIT/MidiGenesis/out/x38-tools/dry2`, read with Python `decimal` (`json.loads(..., parse_float=Decimal)`), the §163
rule: billed = `charged_usd` of results with `usage_reported` true; booked, not billed = `charged_usd` of results with
`usage_reported` false plus `worst_usd` of dispatches with no result. Dispatch ids were de-duplicated across files.

Copies and exclusions (checked, not assumed):
- `evidence/MG-286/*` and `evidence/MG-375/*`: 15 of 16 wire logs are byte-identical (sha256) to their `x38/` twins and
  are counted once. The 16th, `evidence/MG-375/regen-20261208T083626Z-qwen-ctx66048-plan_only`, has no `x38/` twin; it
  holds one local (Qwen) dispatch and 0 USD.
- `rc1-supp/R1-B2B4-seg1-copy` and `rc1-supp/RRX/P3-34-seg1-copy`: every dispatch id is also in the main folder; counted
  once.
- `reserve-build/**` (37 logs): own test rings of the reserve-build probes; outside the five-key total, as in s163.
- `rc1/offline/E44-r2-analysis/tests/fixtures/r6/spend_safety/mg286/wire.jsonl`: a test fixture copied into the
  analysis rerun folder (334 results, 13.016352 in its rows); not a send, excluded.
- Local Qwen dispatches (X38 MG-286 385, MG-375 574): provider `local`, 0 USD.
- Model on every Claude dispatch: `claude-opus-5-5`.

### Per evidence line (research share, frozen build)

| Line | Key | Results billed | Unreported results | Orphan dispatches | Billed | Booked, not billed | Wire total | First / last dispatch (UTC) |
|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | 1 | 228 | 0 | 0 | 9.235848 | 0 | 9.235848 | 12-09 22:34:37 / 23:14:46 |
| RP-031 stage 2 | 1 | 1650 | 0 | 0 | 61.840040 | 0 | 61.840040 | 12-09 23:18:12 / 12-10 03:17:42 |
| R-1 (seg1 key 1, seg2 key 2) | 1, 2 | 178 | 1 | 0 | 8.395776 | 0.188600 | 8.584376 | 12-10 03:21:18 / 03:52:53 |
| R-2 | 2 | 112 | 0 | 0 | 6.619792 | 0 | 6.619792 | 12-10 03:54:55 / 04:23:43 |
| R-3 | 2 | 675 | 1 | 0 | 16.846280 | 0.021040 | 16.867320 | 12-10 04:30:10 / 05:24:38 |
| R-4 | 2 | 1124 | 0 | 0 | 28.353344 | 0 | 28.353344 | 12-10 07:44:54 / 09:15:06 |
| R-5 | 2 | 300 | 0 | 0 | 20.195320 | 0 | 20.195320 | 12-10 09:15:15 / 10:58:49 |
| R-6 | 2 | 331 | 0 | 0 | 8.354504 | 0 | 8.354504 | 12-10 10:59:11 / 11:22:56 |
| **Evidence lines** | | 4598 | 2 | 0 | **159.840904** | **0.209640** | **160.050544** | |

R-1 splits as key 1: 5.758580 billed + 0.188600 booked (the usage-limit refusal, room.log:3, :5), and key 2: 2.637196;
room.log:10 gives the same 5.947180 + 2.637196 = 8.584376. Supplement R-1..R-6 wire total: 88.974656.

Other research-share spend on key 1 before the evidence lines (not evidence): MG-375 accidental run 1.451910 (1.314660
billed + 0.137250 booked, 2 orphans), X38 MG-286 regen 10.258028, X38 MG-375 regen 47.020576.

### Per key (all lanes)

| Key | Results billed | Unreported | Orphans | Billed | Booked, not billed | Wire total | Closing record | Equal |
|---|---|---|---|---|---|---|---|---|
| 1 | 3264 | 1 | 2 | 135.427732 | 0.325850 | 135.753582 | 135.43 / 135.753582 | yes |
| 2 | 5483 | 23 | 0 | 200.080924 | 4.225170 | 204.306094 | 200.08 / 204.306094 | yes |
| 3 | 4200 | 1 | 1 | 200.060880 | 0.439325 | 200.500205 | 200.06 / 200.500205 | yes |
| 4 (P1 only) | 5417 | 0 | 1 | 198.567008 | 0.118805 | 198.685813 | 198.57 / 198.685813 | yes |
| 5 (optimised 128.632328 + ring 70.853456) | 4337 | 0 | 0 | 199.485784 | 0 | 199.485784 | 199.49 / 199.485784 | yes |
| **All** | 22701 | 25 | 4 | **933.622328** | **5.109150** | **938.731478** | 933.622328 / 5.109150 / 938.731478 | yes |

Key assignment: P1 = key 4; O, P5, P2 = key 5 optimised ledger; every other lane by dispatch time against the three
frozen-ring `key_ring` rollover events (key 1 -> 2 at 2026-12-10T03:36:33.834Z in `rc1-supp/R1-B2B4`, key 2 -> 3 at
2026-12-10T15:56:34.279Z in `midi/T2/lofi-1_s1_t1500_k8-a2`, key 3 -> 5 at 2026-12-11T14:29:54.815Z in
`rc1-supp/RRX/P3-34`). Keys 1 and 2 for X38 and RP-031 rest on dispatch time, not on a key label in the lane log
(§175 ruling 4).

Rounding note: `worst_usd` is stored as a binary float in the wire logs (for example `0.11880500000000001`), so the
exact decimal-string sum of booked-not-billed is 5.10915000000000005. At the ledger's 6-decimal precision it is
5.109150. `charged_usd` values are exact 6-decimal strings, so billed is exact.

### Per share (billed)

| Share | Billed | Booked, not billed | Wire total | s163 follow-up 2 | Equal |
|---|---|---|---|---|---|
| Research | 366.953688 | 0.786215 | 367.739903 | 366.953688 | yes |
| Engineering (MIDI M, T1, T1b, T1b-ext) | 220.139392 | 0 | 220.139392 | 220.139392 | yes |
| Reserve (T2, unfrozen build) | 19.329912 | 4.204130 | 23.534042 | 19.329912 | yes |
| Optimised (O, P5, P2) | 128.632328 | 0 | 128.632328 | 128.632328 | yes |
| P1 | 198.567008 | 0.118805 | 198.685813 | 198.567008 | yes |

MIDI-lane spend (engineering, reserve, optimised, P1 shares: 566.668640 billed) is kept apart from the evidence lines
above; no MIDI-lane row is in the evidence-line table (DISC line 1).

### Pass conditions

| Condition | Result | Evidence |
|---|---|---|
| Wire-log totals equal the recorded totals as decimal strings | **pass** | billed 933.622328, booked 5.109150, wire 938.731478; per key and per share equal (tables above) |
| Research share at most 499.00 for evidence lines | **pass** | research share 219.371478 at R-6's last cell (room.log:396); evidence lines' wire 160.050544. Research share final 368.330323 (room.log:726) after the RR, P3 and RND exploratory lines, still under 499.00 |
| RP-031 inside its 40 USD | **pass** | stage 1 wire 9.235848. Stage 2 (61.840040) ran under the paid-supplement cap `--cap 499.00` (EXP 6.1), not the 40 USD stage-1 cap |
| Supplement inside CAPS | **pass** | R-1..R-6 wire 88.974656 against the planned 358.20 (EXP 6.5); each block under its allocation (R-1 8.584376 of 21.55, as room.log:10) |
| No spend after the hard stop | **pass** | last dispatch in any wire log: 2026-12-11T18:13:12.895Z (13:13:12 EST, RR-6B); no wire.jsonl under OUT modified after 2026-12-11 13:15 EST (pruned find) |
| `spend-total` once after the last paid line | **not checked here** | brief forbids running it; the lead's record stands on s163 |

### Discrepancies (XC-08)

1. Research share ledger at R-6's end, 219.371478 (room.log:396), against the research wire logs up to then (MG-375
   accidental 1.451910 + X38 57.278604 + evidence lines 160.050544 = 218.781058): the ledger is **0.590420 higher**. It
   is already there at R-1's end (room.log:10; s163 follow-up 2). Unsourced; the wire total is the record (§175 ruling 5).
2. Ledger-below-wire gaps, as the closing records list them: key 2 11.906370; key 3 1.793488 beyond the explained
   0.439325; key 4 1.843424; key 5 optimised 4.608128. Not re-derived here (they need the ledger values, which only the
   logs give); the wire side of each matches.
3. `evidence/MG-375/regen-20261208T083626Z-qwen-ctx66048-plan_only` has no `x38/` twin, unlike the other 15 evidence
   copies (0 USD; one local dispatch). The closing records say evidence/ is a byte-identical copy of x38/.
4. The OUT working tree is at commit 25b6248625 (12-11 13:19 EST) with uncommitted files; the closing records cite
   a25c2e1b9 (an existing commit, not checked out). The figures above come from the working tree.
