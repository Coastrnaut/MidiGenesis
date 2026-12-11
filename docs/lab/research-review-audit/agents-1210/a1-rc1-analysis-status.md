# A1: RC1 analysis status (research agent, 2026-12-10, about 09:00 EST)

Status: a status report. It changes no protocol, ruling, ledger, deviation row or registered file. It computes no
adherence or quality value, no arm contrast and no rank. Every number below is arithmetic on recorded process fields
(status, error code, charged USD, request counts, folder presence) read from MidiGenesis-out (read-only) at
out-repo commit 235d633f (backup 08:48 EST) and from the live files at about 08:51 EST.

Abbreviations. RPT = `docs/lab/paper/v2/rp031-report.md`. PROT = `docs/lab/paper/v2/rp031-protocol.md`.
SUPP = `docs/lab/paper/v2/paid-supplement-draft.md`. CMD = `docs/lab/paper/v2/rp031-stage1-commands.md`.
SPEND = `docs/lab/research-review-audit/rc1-supplement-spend-plan.md`. BLK = `rc1-supplement-block-checks.md`.
XW = `rc1-fill-crosswalk.md`. X06 = `x06-research-closeout-checklist.md`. RUL = `rulings-2026-12-10.md`.
DISC = `rc1-disclosure-register.md`. OUT = `C:/GIT/MidiGenesis-out`. WS, MG = frozen `midigenesis_ws.exe`,
`midigenesis.exe` from the 3190b5597 bin-root (RPT:27).

## 1. Where RC1 stands

| Part | State | Source |
|---|---|---|
| RP-031 stage 1 (P001-P006, A+B, D, C) | ended | `OUT/rp031/stage1/attempts.md` |
| Stage 2 (P007-P030 A+B, D, C; C2 P001-P030; var-a) | ended 22:18:02 EST 12-09; research spent 130.396822 | `OUT/rp031/stage2/room.log` (last line); `OUT/rp031/stage2/close-spend-total.txt` |
| Supplement R-1..R-6 | all six ran; R-6 ended 06:23:03 EST 12-10; research spent 219.371478 | `OUT/rc1-supp/room.log` (R6-C4-P015 SUMMARY); RUL:117 |
| Research T3 status lines committed | R-6 PASS (RUL:101-118); R-5 D1 PASS (RUL:78-91). R-1..R-4 T3 lines and the T2 fit log are not committed in this repository (room.log 22:21:17 cites "research T2 PASS 22:21") | RUL; `OUT/rc1-supp/room.log` |
| Offline lane (40 entries) | 1 of 40 recorded (E32 not_run, analysis_error, 08:51:34 EST); E08 attempt running since 08:51:35 | `OUT/rc1/offline/operator.log` (last 5 lines) |
| Quiet window (E06, E29, E41, E46, E49; plus E15 attempt 4, E04) | not started; moved to Sunday by the owner | BLK:407-413; RUL:50-54; operator.log 08:51:34 |
| Offline 0 USD analysis steps for the paid lines (RPT §5 steps 6-15) | none run except R-5 D1 rank | no rank, arm R, realisation or attributes output under `OUT/rp031/`; `OUT/rc1-supp/R5-D2-rank/` exists |

New paid study after RC1: the RR replication supplement (`rr-replication-protocol.md`, frozen 9fb36c46a, cap 150.00
from the research share) is labelled "not an RC1 entry" (rr-replication-protocol.md:18, :82). It will spend from the
same share after R-6, so the RC1 evidence-spend snapshot must be taken as the R-6 end value, not a later
`spend-total` (section 5, item F7).

## 2. Inventory of registered and planned RC1 analyses

"Offline step" means a 0 USD step on the frozen binaries that the lead runs after the paid lines (X06:139). None of
the paid-line analyses depends on an RC1 offline E-entry; their dependency is the lead's offline analysis steps.
The E-entry dependencies are the m = 17 family and the T6 gate (rows Z1-Z3).

### 2.1 RP-031 and stage 2 (RPT §5 steps 1-17, tables T1-T8)

| Id | Analysis | Command or method (file:line) | Inputs needed | Inputs now in OUT | Depends on | State |
|---|---|---|---|---|---|---|
| P1 | Close spend record | `RV spend-total` (RPT:123) | spend ledger after last line | `OUT/rp031/stage2/close-spend-total.txt` (stage 2); per-block `*-spend-after.txt` in `OUT/rc1-supp/` | none | stage 2 close exists; RC1 snapshot at R-6 end exists in room.log only (219.371478) |
| P2 | Custody re-check vs index.csv | `cmake -E sha256sum` per file (RPT:124-126; ruling 15883d90a) | each run folder, `songs/index.csv` | `OUT/rp031/stage1/songs/index.csv`, `OUT/rp031/stage2/songs/index.csv`, `OUT/rc1-supp/songs/index.csv` | none | not done by research (needs cmake; outside this agent's rules) |
| P3 | C2 provenance table (RPT §3) | from result.json and wire.jsonl (RPT:127-128) | per line result.json, wire.jsonl | yes, every line folder (e.g. `OUT/rp031/stage2/b5-ab/result.json`, `wire.jsonl`) | none | not filled (RPT:65-67 empty). Process scan: every result.json `model` = claude-opus-5-5, served ids claude-opus-5-5 except empty ids on 2 failed-after-send results (section 3.6) |
| P4 | Attempt ledger (RPT §4) | operator log (RPT:129) | attempts.md, room.log | `OUT/rp031/stage1/attempts.md`; `OUT/rp031/stage2/attempts.md` (only #1-#7; later lines only in `stage2/room.log`); `OUT/rc1-supp/room.log` | none | not filled (RPT:87-89 empty); stage 2 attempts.md stops at #7 |
| P5 | Cell map | RPT:130-134 | b5-ab, b5-d, c-P0nn, c2-P0nn, var-a | all present: `OUT/rp031/stage2/{b5-ab,b5-d,var-a}/cells.jsonl`; `c-P007..c-P030`, `c2-P001..c2-P030` (30 of 30 folders); stage 1 `04-c-P001..P006` | none | can be built now from process fields (section 3.2) |
| P6 | Arm D selection (stage 2) | `WS studio lab rank --pool <dir> --ranker composite --json` (RPT:135-138) | per-brief pool.json of the k = 10 plans | plans in `OUT/rp031/stage2/b5-d/mgl/`; no stage-2 rank folder exists | offline step | not run |
| P7 | Arm R | `WS studio lab arm --arm A0 --prompt <text> --seed 1 --out <R dir>/P0nn.mid --json` (RPT:139-140) | tuning.json prompt text | no arm R folder in OUT | offline step | not run |
| P8 | Validity (parse, compile, realise at seeds 1-5) | `WS studio mgl validate` and `MG mgl compile --seed 1..5` (RPT:141-148) | each plan .mgl | plan folders `mgl/` in b5-ab, b5-d, var-a; arm C plans inside each aisong folder | offline step | not run (T2 empty). Route status counts in 3.2 are not T2 |
| P9 | Adherence (E63 rule, realised notes) | `WS studio lab attributes ... --mode e63 --json` (RPT:149-163) | realised songs from P8 | none yet | offline step; only after the whole study ends (SUPP:56; RPT:96) | not run. Awaits P8 |
| P9b | Undefined-key sensitivity (T3b) | recount, ruling dd710290c (RPT:159-161) | P9 output with realised key confidence | none | P9 | not run |
| P9c | Route final song sensitivity (T3 row) | ruling 15883d90a (RPT:110-111, :146-147) | aisong kept songs | `OUT/rp031/*/songs/aisong/` | P9 | not run |
| P10 | Descriptive tables T1-T3, T6 | medians, ranges; optional `WS studio stats bootstrap` (RPT:164-165) | P8, P9; wire logs for T1 | wire logs yes | P8, P9 for T2/T3 | cost part of T1 computable now (section 3.4); rest not run |
| P11 | Registered constants | `WS studio stats describe --json` (RPT:166) | none | - | offline step | not run |
| P12 | Registered contrasts C vs A, B, D (ITT; PP sensitivity) | `WS studio stats paired --params '{... "test": "wilcoxon", "alternative": "greater", "hl": true, "mde_power": 0.80, "alpha": 0.05}' --json` (RPT:167-172; family SUPP:31) | per-brief ITT values from P9 for A, B, C, D | none | P6, P8, P9 | not run. Exploratory (RPT:9-13) |
| P13 | Holm m = 3 | `WS studio stats adjust --params '{"correction": "holm", "p": [...]}' --json` (RPT:173) | 3 ITT p values from P12 | none | P12 | not run |
| P14 | C2 block (T5) | per-brief C2 - C, median, range (RPT:174-175) | P9 for C and C2 | none | P9 | not run |
| P15 | Variance block (T6), arm A 4 samples | per-brief range and SD, medians; no ICC (RPT:176-178; ruling c0727899d) | P9 for A seed 1 and var-a seeds 2-4 | none | P9 | not run |
| P16 | Cost per cell for Round 7 (RPT §7) | from wire logs (RPT:179) | cells.jsonl usd; aisong wire totals | yes | none | computable now; computed in 3.4 (not written into RPT) |
| P17 | T7 per-brief table, truncation columns | RPT:162-163, :274-281 (ruling fcb838c67) | P9; role results in result.json | role results yes | P9 for the adherence columns | truncation counts computed in 3.5; adherence columns not run |
| P18 | T8 Qwen stratum | declared not part of this release (RPT:283-286) | - | - | - | not run by design |
| P19 | Write-up and report sha256 | RPT:180 | all above | - | all above | open (RPT still "SKELETON", RPT:1) |

### 2.2 Supplement R-1..R-6 (SPEND, exploratory, descriptive only)

SPEND names the statistics but gives no separate commands; realisation and scoring reuse RPT steps 8-9 (SPEND:85-86;
X06:139). RPT has no table for any supplement block (RPT:182-286), and XW §3.2 (XW:155-160) lists only the two
original paid sheets; the supplement sheet is rev11-fill-sheets.md:1124 (§6.5).

| Id | Analysis | Protocol (file:line) | Inputs needed | Inputs now in OUT | Depends on | State |
|---|---|---|---|---|---|---|
| S1 | Balanced-repeat variance per arm (B 4 samples, C 3 samples, D 2 draws), per-brief range and SD and their medians; no ICC, no test | SPEND:72-90 (statistic :85-86) | P9 values for B s1 + R-1 s2-4; C + C2 + C3; D + D2 | B: `rp031/stage2/b5-ab`, `rc1-supp/R1-B2B4`; C: stage 1/2 C, `c2-*`, `rc1-supp/R3-C3-P001..P030` (30/30); D2: `rc1-supp/R5-D2` | P8, P9; D2 needs D1 (done) and stage-2 P6 | not run |
| S2 | Effort ablation on C (low, medium, high) and A (low, medium, high), medians and ranges per effort | SPEND:92-109 (compare :103-104) | P8, P9 for R-2 A-low/A-high, R-4 C-low/C-high; RC1 medium cells | `rc1-supp/R2-A-low`, `R2-A-high-n6`, `R2-A-high`, `R4-Clow-P001..P030`, `R4-Chigh-P001..P030` (30/30 each) | P8, P9 | not run. Cost and route-status parts in 3.2-3.4 |
| S3 | D2 offline rank (D1) | SPEND:81-82, :161; BLK:64, D1 at BLK:119; RUL:26-35 | 300 D2 plans | `OUT/rc1-supp/R5-D2-rank/P001..P030/rank.json`, `missing.csv`, `rank-run.log` | none | done; research audit PASS (RUL:78-91): 20 briefs ranked, 10 with no plan |
| S4 | C4 tail (4th C sample P001-P015) | SPEND:162 | P9 | `rc1-supp/R6-C4-P001..P015` (15/15) | P8, P9 | not run |
| S5 | Test-retest summary per arm for the 400 study's T3 (one row per arm, beside T3) | SPEND:134-141 | S1 outputs | as S1 | S1 | not run |
| S6 | Engine seeds 6-10 realisation sensitivity (0 USD, "maybe") | SPEND:126-132; owner of the decision: research after R-6 (X06:258) | plans | as P8 | research decision; offline step | not decided |
| S7 | Effort-specific refusal rate, descriptive | RUL:46 | plan.status per brief | yes | none | computable now (3.2) |

### 2.3 Items that need RC1 offline entries

| Id | Analysis | Source | Needs | State |
|---|---|---|---|---|
| Z1 | MG-820 claim table: Holm once over the 17 contrasts, not-run members at p = 1 | X06:138 (XC-12); XC-15 at X06:141 | result.json of E02, E03, E04, E05, E06, E08, E10, E17, E29, E31, E32, E47, E50, E52, E59 (E43, E63 at p = 1) | awaits offline entries E02, E03, E04, E05, E06, E08, E10, E17, E29, E31, E47, E50, E52, E59 (E32 recorded not_run, p = 1) |
| Z2 | E39 census after its primaries; E26 bundle last | X06:138 | all other entries | awaits offline entries E39, E26 and all their inputs |
| Z3 | T6 "experiments done" item 1 | X06:29-36; BLK:369-386 | 40 of 40 offline entries recorded | 1 of 40 recorded |

## 3. Descriptive process tables (computed now)

Method: Python `-I`, reading only `arm, prompt, seed, status, error, usd, requests, tool_calls, model, mock` from
cells.jsonl, and only `plan.status, plan.reasons, plan.offline_fallback_used, final.committed, generation.status,
wire_log_totals, checkpoint, wire.results[].{ok, stop_reason, response_model}` from aisong result.json. Error strings
were reduced to their diagnostic code. "Route ok" is the route's own cell status, not the registered validity of RPT
step 8.

### 3.1 Spend per line (charged USD from each line's `wire_log_totals.charged_usd`)

| Stage / block | Lines | Charged USD | Research spent after | Allocation (SPEND §3) |
|---|---|---|---|---|
| Stage 1 | A+B 1.334348; D 4.153880; C P001-P006 3.747620; connect and C P001 attempt 1 sent 0 | 9.235848 | 68.556782 (CMD:151) | 40.00 |
| Stage 2 | A+B b2-b5 5.268584; D b2-b5 16.439380; C P007-P030 13.206520; C2 16.138848; var-a 10.786708 | 61.840040 | 130.396822 (`stage2/close-spend-total.txt`) | plan 165.802800 at 2x (CMD:152-154) |
| R-1 B2-B4 | seg1 5.947180 + seg2 2.637196 | 8.584376 | 138.981198 | 21.55 |
| R-2 A-low, A-high | 2.529672; 0.709100 (n6) + 3.381020 | 6.619792 | 145.600990 | 29.66 |
| R-3 C3 | 30 briefs | 16.867320 | 162.468310 | 46.17 |
| R-4 C-low, C-high | 9.113324; 19.240020 | 28.353344 | 190.821654 | 138.51 |
| R-5 D2 (+ D1 rank 0) | 300 plans | 20.195320 | 211.016974 | 49.23 |
| R-6 C4 | 15 briefs | 8.354504 | 219.371478 | 23.09 |
| Supplement total | | 88.974656 | | 358.20 incl. 50 reserve |

Checks (arithmetic): 68.556782 + 61.840040 = 130.396822; 130.396822 + 88.974656 = 219.371478, equal to the R-6 end
value (RUL:117). Each block's delta equals its endcheck "research spend delta" (`OUT/rc1-supp/*-endcheck.txt`,
room.log SUMMARY lines). Held reservation on the research share: 0.137250 (RUL:119-121). Ring reserved after stage 2:
0.130600 (`close-spend-total.txt`); after R-5: 0.147432 (`R5-D2-endcheck.txt`).

### 3.2 Cells per block by route status

Bench blocks (one row per cell; final N = 30 folders include replayed stage 1 cells):

| Block (folder) | Arm | Cells | Route ok | Failed | Not run |
|---|---|---|---|---|---|
| S1 A+B (`rp031/stage1/02-ab`) | A | 6 | 5 | 1 | 0 |
| | B | 6 | 0 | 6 | 0 |
| S1 D (`rp031/stage1/03-d`) | D plans | 60 | 17 | 43 | 0 |
| S2 A+B N=30 (`rp031/stage2/b5-ab`) | A | 30 | 13 | 17 | 0 |
| | B | 30 | 0 | 30 | 0 |
| S2 D N=30 (`rp031/stage2/b5-d`) | D plans | 300 | 59 | 241 | 0 |
| | D briefs with at least 1 route-ok plan | 30 | 23 | 7 (no plan) | 0 |
| S2 var-a (`rp031/stage2/var-a`) | A s2-s4 | 90 | 44 | 46 | 0 |
| R-1 (`rc1-supp/R1-B2B4`) | B s2-s4 | 90 | 0 | 89 (loop limit) + 1 (P022 s2, provider usage-limit refusal, not resent) | 0 |
| R-2 (`rc1-supp/R2-A-low`) | A low | 30 | 6 | 24 | 0 |
| R-2 (`R2-A-high-n6` + `R2-A-high`) | A high | 30 | 17 | 13 | 0 |
| R-5 (`rc1-supp/R5-D2`) | D2 plans | 300 | 43 | 257 | 0 |
| | D2 briefs with at least 1 route-ok plan | 30 | 20 | 10 (no plan; rank `ok: false`, RUL:86) | 0 |

Aisong blocks (one row per brief):

| Block | Briefs | Committed (rc 0) | Plan refused (rc 3, 1386e257b) | Other failure | Not run / not started |
|---|---|---|---|---|---|
| C, stage 1 P001-P006 | 6 | 6 | 0 | 0 | 0 (P001 attempt 1 rc 2, nothing sent, not a cell; stage1/attempts.md #4) |
| C, stage 2 P007-P030 | 24 | 22 | 2 (P011, P025) | 0 | 0 |
| C2 P001-P030 | 30 | 26 | 4 (P001, P009, P021, P025) | 0 | 0 |
| R-3 C3 P001-P030 | 30 | 28 | 1 (P017) | 1 (P010, rc 3, HTTP 503 on call 10 after send; plan proposed and song committed; recorded failed under ITT, DISC:499-505) | 0 |
| R-4 C-low P001-P030 | 30 | 19 | 11 (P002, P004, P007, P011, P012, P013, P015, P019, P022, P023, P024; RUL:37-46) | 0 | 0 |
| R-4 C-high P001-P030 | 30 | 30 | 0 | 0 | 0 |
| R-6 C4 P001-P015 | 15 | 14 | 1 (P001; RUL:109-116) | 0 | 0 |

No block had a "not run (cap)", "not started (room)" or time-stop cell; every S1 room line logged "run"
(`OUT/rc1-supp/room.log`; RUL:104-107 for R-6). E2 re-sizes all gave n = 30 (room.log 23:07:05 for A-high; 03:02:38
for C-low and C-high).

Samples per brief now on record (medium unless stated): A 4 (s1 + var-a s2-s4), plus A-low 1 and A-high 1; B 4 (s1 +
R-1 s2-s4); C 3 (C, C2, C3) and 4 on P001-P015 (C4), plus C-low 1 and C-high 1; D 2 draws of k = 10 (D, D2). This
meets the SPEND 2.2 balance rule (SPEND:75-78).

### 3.3 Failure codes by count

Bench cells (count of failed cells by diagnostic code; `bench.real.invalid_plan` prefix omitted):

| Code | S1 A | S1 B | S1 D | S2 A (N=30) | S2 B | S2 D (N=30) | var-a | R-1 | R-2 low | R-2 high | R-5 D2 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| tool.loop_limit | | 6 | | | 30 | | | 89 | | | |
| claude.invalid_request_error | | | | | | | | 1 | | | |
| mgl.parse.unexpected_token | | | 23 | | | 121 | | | | | 147 |
| mgl.sem.unknown_reference | | | 12 | 14 | | 69 | 31 | | 7 | 10 | 63 |
| mgl.arr.unknown_instrument | | | 5 | 2 | | 19 | 6 | | 9 | | 16 |
| mgl.harm.cadence_mismatch | 1 | | 1 | 1 | | 9 | 3 | | 2 | | 13 |
| mgl.parse.expected | | | | | | 10 | | | | | 4 |
| mgl.sem.unknown_role | | | | | | 9 | 2 | | 1 | | 8 |
| mgl.sem.unknown_engine | | | 1 | | | 2 | 2 | | 1 | | 2 |
| mgl.sem.unknown_param | | | 1 | | | 1 | 1 | | 3 | 1 | 2 |
| mgl.compile.engine_failed | | | | | | 1 | | | | 1 | 1 |
| mgl.harm.bar_range | | | | | | | | | 1 | | |
| mgl.harm.unknown_roman | | | | | | | | | | | 1 |
| mgl.sem.unknown_chord | | | | | | | | | | 1 | |
| mgl.patch.overlap | | | | | | | 1 | | | | |
| Total failed | 1 | 6 | 43 | 17 | 30 | 241 | 46 | 90 | 24 | 13 | 257 |

S2 columns include the replayed stage 1 cells, so S1 and S2 columns overlap.

Aisong plan refusals (briefs by code set in `plan.reasons`, positions dropped):

| Code | C (S2) | C2 | C3 | C-low | C4 |
|---|---|---|---|---|---|
| mgl.parse.unexpected_token | 1 | 2 | | 4 | 1 |
| mgl.arr.unknown_instrument | | 2 | 1 | 7 | |
| lint.range.role_gate | 1 | | | | |

Other aisong failure: `http.503` server_error after send, 1 (R-3 P010; DISC:499-501).

### 3.4 Cost per cell (charged USD, wire log; the RPT §7 deliverable, not yet written into RPT)

| Arm | Cells | Median | Min | Max | Requests per cell, median (range) |
|---|---|---|---|---|---|
| A (medium, s1, N=30) | 30 | 0.120858 | 0.036108 | 0.191884 | 2 (1-2) |
| B (medium, s1, N=30) | 30 | 0.098036 | 0.050468 | 0.217532 | 2 (2-2) |
| C (P001-P030, stage 1 + 2) | 30 | 0.579464 | 0.145104 | 0.769500 | 24 (2-25) |
| D (per brief, 10 plans, N=30) | 30 | 0.681920 | 0.399020 | 1.086220 | 20 per brief |
| C2 | 30 | 0.578394 | 0.131364 | 0.724672 | 23 (2-26) |
| var-A (s2-s4) | 90 | 0.119384 | 0.036408 | 0.291212 | 2 (1-2) |
| B, R-1 (s2-s4) | 90 | 0.094556 | 0.000000 (P022 s2; its 0.188600 worst-case charge is on the share, not the cell, DISC:486-489) | 0.174240 | 2 (1-2) |
| A low (R-2) | 30 | 0.085170 | 0.035868 | 0.116320 | 2 (1-2) |
| A high (R-2) | 30 | 0.140308 | 0.060972 | 0.260768 | 2 (1-2) |
| C3 (R-3) | 30 | 0.584796 | 0.155300 | 0.749428 | 24 (2-26) |
| C low (R-4) | 30 | 0.387452 | 0.097804 | 0.484328 | 20 (2-24) |
| C high (R-4) | 30 | 0.646324 | 0.530352 | 0.812816 | 23 (20-26) |
| D2 (R-5, per brief) | 30 | 0.671170 | 0.404160 | 1.146100 | 10 per brief |
| C4 (R-6) | 15 | 0.578560 | 0.130880 | 0.679528 | 24 (2-25) |

Failed cells are included at their charged cost (ITT, ruling 1386e257b). Arm B cells with at least one tool call in
the answer: 30 of 30 (S2 B) and 89 of 90 (R-1); arms A and D: 0 (the T1 tool-call column, RPT:197-199).

### 3.5 Truncated or failed role results per aisong block (T7 / S2 count; ruling fcb838c67)

Count of `wire.results` with `ok` false or `stop_reason` max_tokens. Descriptive only; changes no cell.

| Block | Total | Briefs with at least 1 | Median per brief | Max |
|---|---|---|---|---|
| C stage 1 | 17 | 6 of 6 | 2.5 | 5 |
| C stage 2 (P007-P030) | 73 | 22 of 24 | 3 | 6 |
| C2 | 85 | 26 of 30 | 3 | 6 |
| C3 (R-3) | 89 | 28 of 30 | 3 | 5 |
| C low (R-4) | 2 | 2 of 30 | 0 | 1 |
| C high (R-4) | 149 | 30 of 30 | 5 | 7 |
| C4 (R-6) | 48 | 14 of 15 | 4 | 5 |

The R-3 and R-6 totals equal the lead's S2 counts in room.log (89; 48, RUL:108).

### 3.6 Provenance and replay fields (all paid lines)

Across every bench line and every aisong brief folder above: `uncertain_not_resent` 0, `dispatched_without_result`
0, `replay_refused` 0, `refused_by_cap` 0, `offline_fallback_used` false, mock false, result `model` claude-opus-5-5.
Served (`response_model`) ids are claude-opus-5-5 except two empty ids on results that failed after send: R-1 P022 s2
(HTTP 400 usage limit) and R-3 P010 (HTTP 503). Replay on stage 2 block 2: A+B 23, D 60, refused 0, as required
(X06:116; `stage2/room.log` 18:23:03, 18:41:26).

## 4. Offline entries (42; 40 to record)

From `OUT/rc1/offline/operator.log` and XW:106-149.

| State | Entries |
|---|---|
| Recorded | E32: not_run, analysis_error (08:51:34 EST 12-10; RUL:55-59) |
| Running now | E08 (attempt 3, folder E08-r2, started 08:51:35) |
| Quiet window (Sunday) | E06, E29, E41, E46, E49; E15 attempt 4 (attempts 1-3 not of record: wrong_build, dirty_tree, runner timeout; RUL:50-54); E04 HELD "(quiet window)" (operator.log 08:51:34) |
| Not started | E01, E02, E03, E05, E07, E09, E10, E11, E13, E14, E17, E26, E31, E34, E35, E36, E39, E42, E44, E47, E48, E50, E51, E52, E56, E57, E58, E59, E60, E64, E65 (E03, E17, E31, E52 have refused 21:09 attempt-1 folders: wrong_build, nothing executed) |
| Registered not_run (holdout sealed) | E43, E63 (no run folder expected, XW:133, :147) |

Custody note: out-repo commit 235d633f excludes `rc1/offline/E32-r2/bundle.zip` (358 MB, over GitHub's file limit;
commit message). The recorded E32 record is therefore not wholly in MidiGenesis-out.

## 5. Flags for research

- F1. RPT has no tables or steps for R-1..R-6 (RPT:182-286); SPEND gives only the statistic (SPEND:85-86, :103-104).
  The supplement fill sheet is rev11-fill-sheets.md:1124. A table layout for S1, S2, S4, S5 is needed before XC-13.
- F2. P022 s2 (R-1): DISC:489 says "operational missingness, excluded from ITT; sensitivity row: counted as 0". DISC:505
  says R-3 P010 is failed "under ITT, as for P022 s2". The two readings differ; one must be settled before S1 is computed.
- F3. R-3 P010 has a proposed plan and a committed song (result.json `plan.status` proposed, `final.committed` true) but
  is recorded failed under ITT (DISC:505). Ruling 15883d90a makes arm C's cell its committed plan realised offline
  (RPT:110-111). Research should state which rule governs P010's C3 cell.
- F4. Arm B: every B cell on record is a route failure (30 of 30 S2; 90 of 90 R-1). By ruling 15883d90a they are 0
  under ITT. No B cell has a plan, so the PP sensitivity row for C vs B (RPT:251) has no eligible pair from realised
  B cells. Research should say how T4's PP C vs B row is reported (likely not estimable), before P12 runs.
- F5. XC-02a asks "Reserved 0 after the last line" (X06:116). Stage 2 closed with ring reserved 0.130600
  (`close-spend-total.txt`); the share holds 0.137250 (RUL:119-121). Both go to XC-04/05 by ruling; XC-02a cannot be
  marked PASS on its literal text until that reconciliation is recorded.
- F6. Stage 2 `attempts.md` stops at attempt #7 (c-P011); attempts after it exist only in `stage2/room.log`. RPT §4
  must be filled from room.log.
- F7. RR (frozen 9fb36c46a, cap 150, research share) will spend after R-6. The T6 item 3 snapshot (BLK:379-380) should
  use 219.371478 at R-6 end and the per-line wire sums of section 3.1, with RR kept apart.
- F8. Committed T3 lines exist only for R-6 and R-5 D1. The T2 fit log (F1-F6) and T3 for R-1..R-4 are not in the
  repository (room.log 22:21:17 cites "research T2 PASS 22:21"). XC-02b/XC-02c need them on a named commit.
- F9. X06's quiet-window rows still read "right after R-6" (X06:115, BLK:400); the owner moved it to Sunday (BLK:407-413).
  XC-38 still notes BLK K14 lists three entries (X06:189); BLK:91 now lists five.

## 6. What research must still do before the T6 verdict

T6 needs the five "experiments done" items (X06:29-36) and the "before" rows (X06:47-50; BLK:383-384).

1. XC-02a: write the stage 2 close check on a commit, from `stage2/room.log` and `close-spend-total.txt`, with F5
   recorded as the reserved-amount exception.
2. XC-02b, XC-02c: commit the T2 fit log (S0 130.396822, R0, CAPS 499.00, ranks R-1..R-6 all included) and T3 status
   lines for R-1, R-2, R-3, R-4 (R-5, R-6 done at RUL:91, :118); include the R-1 segment and key-switch facts and R-3
   P010 (F2, F3).
3. XC-03: send T4 released room as restated, 279.491272 (RUL:120); done in substance by ruling, the message record is
   needed.
4. Wait for the offline lane: 39 of 40 entries still to record (section 4), 7 of them in the Sunday quiet window.
   Then T6 item 1 can read "40 of 40".
5. XC-01: send "research quiet" (T1) at the Sunday window start; stop all research agents and hashing; T5 at "window
   closed".
6. T6 item 2: confirm every evidence block-end commit and offline record is in MidiGenesis-out with its index, and
   resolve the E32-r2 bundle.zip exclusion (section 4); holdout path check 0.
7. XC-08 snapshot (T6 item 3): `spend-total` plus per-line wire sums (section 3.1), with RR and MIDI spend kept apart.
8. XC-06, XC-10 snapshots (T6 item 4): bin-root vs cddd8b152 (46/46) per window and every evidence run folder vs its
   MANIFEST or index.csv (P2). Research hashing runs only outside the quiet window.
9. XC-04 then XC-05: merge main into research/paper; run governance/docs ctest through the test token (try mode;
   rc 2 means not run).
10. Settle F2, F3 and F4 in a dated research ruling before any adherence value exists, so the analysis rules stay
    outcome-blind.
11. Send T6 with a sha (BLK:369-386).

Not needed before T6 (they may follow, X06:133-141): the RPT offline steps P6-P17 (lead runs, research writes),
S1-S7, Z1-Z2, XC-07, XC-09, XC-11 to XC-15.
