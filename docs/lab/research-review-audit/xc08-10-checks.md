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

## XC-09: run inventory

Sources: `rc1/offline/operator.log` (155 lines) and `operator-binary.log` (51), `rp031/stage1/attempts.md`,
`rp031/stage2/room.log` (256), `rc1-supp/room.log`, every `cells.jsonl` and `result.json` of the evidence folders. The
filled tables are in [../paper/experiments.md](../paper/experiments.md) sections 5.3, 6.3 and 6.5 (shells replaced).

### Offline entries (42)

| Status | Count | Entries |
|---|---|---|
| ran (support, null or contrary) | 25 | E01 E02 E03 E04 E05 E06 E07 E08 E09 E10 E11 E17 E34 E36 E39 E41 E42 E47 E48 E49 E50 E59 E60 E64 E65 |
| not estimable | 10 | E13 E14 E29 E31 E35 E46 E51 E56 E57 E58 |
| not run, own reason | 5 | E15 (bundle write failure, dv 65), E26 (§98, dv 54), E32 (analysis_error), E44 (analysis_error, analysis timeout), E52 (method_not_validated) |
| not run, holdout_sealed | 2 | E43, E63: no operator-log line, no folder, no binary line |
| **Total** | **42** | |

Attempts: 50 run lines in the operator log over 39 entries (E26, E43, E63 never invoked). E15 4 (21:09 wrong_build
refusal, 21:37 dirty_tree refusal, r3, r4); E03, E04, E08, E17, E31, E32, E52 2 each (the 21:09 first pass, which
refused itself as wrong_build with nothing executed, op.log:10, then r2); E39 2 (r2 stopped by the lead, §95, then r3);
the other 30 entries 1 each. `operator-binary.log` has 51 lines: those 50 plus one `--dry-run` into the temp folder at
21:08:37 on 12-09. No hidden retry: every run folder under `rc1/offline` maps to a run line, except the two
analysis-only side folders E32-r3-analysis and E44-r2-analysis (deviation items 46 and 49; op.log:67 for E44), which are
beside the record. Every result.json outcome equals its operator-log outcome.

### Paid evidence lines

| Line | Units planned | Units with a status | Ok | Failed (ITT) | Refused before dispatch | Uncertain, not resent | Requests (wire) | Operator-log count |
|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | 6 briefs (A, B, C 6 each; D 60 plans) | 6 | 28 cells | 50 | 2 | 0 | 228 | attempts.md: 10 rows, sent column sums to 228 |
| RP-031 stage 2 | 30 briefs (A, B, C, C2 30 each; D 300 plans; var-A 90) | 30 | 170 cells | 340 | 0 | 0 | 1650 | room.log: 63 folder end lines (62 "OK/rc" lines + c-P011 STOP line :26), dispatch sum 1650 |
| R-1 | 90 cells | 90 | 0 | 90 | 0 | 0 | 179 | room.log:3, :9, :10 |
| R-2 | 60 cells | 60 | 23 | 37 | 0 | 0 | 112 | 3 SUMMARY lines |
| R-3 | 30 briefs | 30 | 29 | 1 | 0 | 0 (one HTTP 503 role request inside P010, not resent) | 676 | 30 SUMMARY lines |
| R-4 | 60 briefs | 60 | 49 | 11 | 0 | 0 | 1124 | 60 SUMMARY lines |
| R-5 | 30 briefs (300 plans) | 30 | 43 plans; 20 briefs | 257 plans | 0 | 0 | 300 | 1 SUMMARY line |
| R-6 | 15 briefs | 15 | 14 | 1 | 0 | 0 | 331 | 15 SUMMARY lines |

No SUMMARY or end line is duplicated, so no folder ran twice. Checkpoints replayed earlier answers (stage 2 b3-b5,
R-2 A-high 9 answers from A-high-n6) and `replay_refused`, `refused_by_cap` and `uncertain_not_resent` are 0 in every
result.json read.

Reason codes of every refusal and failed brief:
- Pre-dispatch refusals (stage 1): `keyfile.path_empty` (step 1 connect, 0 requests, skipped by ruling); usage refusal
  before dispatch on C P001 attempt 1 (rc 2, 0 requests).
- Provider refusals: R-1 P022 seed 2, HTTP 400 usage limit on key 1 (`claude.invalid_request_error`, booked 0.188600,
  not resent; room.log:3, :5). R-3 P010, HTTP 503 `server_error` on one role request (booked 0.021040, not resent;
  room.log:66).
- Refused plans (aisong, no song, no fallback, counted ITT; 19): `mgl.parse.unexpected_token` 8 (c-P011, c2-P001, c2-P025,
  R4-Clow P002, P004, P007, P013, R6-C4-P001); `mgl.arr.unknown_instrument` 10 (c2-P009, c2-P021, R3-C3-P017, R4-Clow
  P011, P012, P015, P019, P022, P023, P024); `lint.range.role_gate` 1 (c-P025). Codes read from each result.json
  `plan.reasons`.
- Bench cell failures carry their codes in `cells.jsonl` (`error`): `tool.loop_limit` for every arm B / claude-tools
  failure (6 + 30 + 89), and `mgl.*` validation codes for arms A and D (counts in EXP 6.3).

S0, R0 and the included ranks: S0 130.396822, R0 368.603178, CAPS 499.00, R-1 to R-6 all included (BLK line 456;
rc1-supp/room.log:1). The research wire sum at stage 2's end is 129.806402 (MG-375 accidental 1.451910 + X38 57.278604
+ stage 1 9.235848 + stage 2 61.840040), 0.590420 below S0: the same unsourced difference as XC-08 discrepancy 1.

Lanes outside the evidence lines (RR, ring P3, RND, MIDI): their stops and not-run reasons are the closing records'
section 1 with research's §175 rulings; this step did not re-inventory them cell by cell.

### Pass conditions

| Condition | Result | Evidence |
|---|---|---|
| Every planned unit has exactly one status | **pass** for the 42 entries, the 36 RP-031 briefs and the 285 supplement units; **open** for arm R (offline A0) | arm R has no folder under `rp031/` |
| Attempt counts equal the operator log | **pass** | 50 offline run lines = 50 non-dry binary lines; 228 and 1650 stage requests equal attempts.md and room.log; one end line per paid folder |
| Every refusal names its reason code | **pass** | list above |
| No hidden retry | **pass** | no duplicate end line; replays only from checkpoints; the two analysis-only folders are disclosed by deviation items 46 and 49 |
| EXP 5.3, 6.3 and 6.5 filled; totals add up | **pass**, with unit counts of the offline entries marked "XC-14" and Holm-adjusted p marked "XC-12" | 25 + 10 + 7 = 42; 36 of 36 briefs; 285 of 285 units, 135 + 150 = 285; 2722 requests, 88.974656 USD |

### Discrepancies (XC-09)

1. Arm R (offline A0, stage 1 and 2): no output folder in the results repository; its status is not established.
2. E15's operator-log reason (op.log:133, "runner timeout") differs from deviation item 65 (bundle write failure, zip64);
   the table uses item 65 and names both.
3. E39-r3 has no RECORDED operator-log line yet (§175 ruling 6); its outcome comes from result.json 7a340354....
4. E04's result.json reports `p_raw` 0.0 with no primary `n_units`; a raw p of exactly 0 should be checked in XC-14.
5. Stage 2 ran through two driver copies: `rp031-s2b.sh` from 18:51:09 on (stage2/room.log:27, after the c-P011 stop),
   which narrows closing-record gap 6 (which copy ran).
