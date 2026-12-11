# B62: BLK "## Record" section, C12 of b53 completed (2026-12-10, about 12:05 EST)

Doc-only, outcome-blind. Input: agents-1210b/b53-t6-paperwork-drafts.md §3 (C12), sha256
04b7a009e7495b8576c339e72b97ee32bca9b8551b551b6989172fe085a823fb at research/paper 9865d17f1. This file fills the K05
tallies b53 left as `____` and re-checks every lock-free time and room.log line number C12 cites. Dates and times of
research's sign-off (`research 2026-12-__ __:__ EST`) stay open: they are written when research appends the section.

## 1. Sources (all read-only, MidiGenesis-out at 2b0788763)

Short names used in the per-value table (§3):

| Name | Path under C:/GIT/MidiGenesis-out | sha256 |
|---|---|---|
| RL | rc1-supp/room.log (401 lines, last commit 235d633fa) | cb8abf0ab61569faf400049f1bab846a3aff354d44acf0c80261303a50a932b2 |
| R1T | rc1-supp/R1-B2B4.txt | 6f734fec4ec7e3e11c930f004b03c3996ab41778ea32f48e3daa0976803c3319 |
| S2RL | rp031/stage2/room.log | b219b4337a1fd759b8d910c0156bd5999bd17c64128674918b6b9606bbbf1721 |
| C-R1 | rc1-supp/R1-B2B4/cells.jsonl (90 rows) | 712d11fbab1202ba3e7c408d890626ef54b1890d705c7ef5fa82a7d461f37ba3 |
| C-AL | rc1-supp/R2-A-low/cells.jsonl (30 rows) | 2958935c4eb2f958e3a7f33e401e21cf86ef63dc71e06f43d6e9370fe7bd8cb0 |
| C-N6 | rc1-supp/R2-A-high-n6/cells.jsonl (6 rows) | 82338a0a0fa43219c83d372333c28311c3c03db3b8fcb6849f909d3c57355c29 |
| C-AH | rc1-supp/R2-A-high/cells.jsonl (30 rows) | c0eecd928808938864ad70282eec9a5227ca48fa4fc7f5e8952ac9c949ac5e59 |
| C-D2 | rc1-supp/R5-D2/cells.jsonl (300 rows) | 3b3c34f6fae047b51c60d083e7680dfff77f070f28102933db42b7ab84dfc82e |
| W-AL | rc1-supp/R2-A-low/wire.jsonl (59 dispatch, 59 result) | e9e3f8e707ad9a073dcacee6885281b25a54e09873d7d5a81f596a74e7c0f343 |
| W-N6 | rc1-supp/R2-A-high-n6/wire.jsonl (9 dispatch, 9 result) | 1b5432dd7e6b7e499b8526c2a3fc14ba445036ff688b42e3081a61f5912f2561 |
| W-AH | rc1-supp/R2-A-high/wire.jsonl (44 dispatch, 44 result) | 8786efe0969b1fb9fff2d82fc693284b2e27bab9f546ffcdd24bcfb8867861c0 |
| K-AH | rc1-supp/R2-A-high/checkpoint.jsonl (53 dispatch, 53 answer) | 988f242dc78f26f01d4a7ba78be3c88d9805ee33052c1200d14b5317807dc684 |
| W-D2 | rc1-supp/R5-D2/wire.jsonl (300 dispatch, 300 result) | b2554a4dbfe6c431122689f089e25fd7ddfb5d778ff1ca6606d815ebfb8aeb45 |
| ECS | rc1-supp/endcheck-summary.txt | 54529eef3bb367976fe022cc034e9fe6096869ad951f65be76abb0b13a246b23 |
| IDX | rc1-supp/songs/index.csv (162 lines = header + 161 rows; hash only, not opened) | 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7 |
| SP15 | rc1-supp/R6-C4-P015-spend-after.json (hash only) | 90f353cef7497aae00513a9b88e2a71d50fe830fa8624fd9f631cfe9d28b1361 |
| BLK | docs/lab/research-review-audit/rc1-supplement-block-checks.md (research/paper 9865d17f1), K05 at line 82 | 3665bc90e422326f0154ba226d40f86b50af53fd1bef6b41743fde1620acbf1d |
| RUL | docs/lab/research-review-audit/rulings-2026-12-10.md (research/paper 9865d17f1) | 1f8487b8caed2631090c6bffbfdfe0b7d05bf3878309cbb738a39aa95ebe53fc |

Fields read. RL: only the time, line name, `start`, `end rc=N`, `plan.status=` and `fails N` tokens (extracted with
`grep -o 'R[346]-C[a-z0-9]*-P[0-9]* \(start\|end rc=[0-9]* plan.status=[a-z_]*\)'` for the aisong blocks), plus the
lines C12 already cites. cells.jsonl: row count, `"prompt":"Pnnn` id prefix with `"seed"` (distinct cells), `"real"`,
`"mock"`, `"usage_complete"`. wire.jsonl and checkpoint.jsonl: `"event"` value counts only. No result.json, result.md,
metric, plan, song, .mid or .mgl file was opened; index.csv was hashed, not read.

**Not used: the cells.jsonl `"status"` field.** It is not a process status. In R-1 it does not match the process record
(RL:3 and RL:10 give 89 cells run and 1 failed; the field does not split that way), and RUL §20.7 treats R-1 as
"route failures" for every cell, a measured quantity. Its values were tallied once before this was noticed (see §4,
disclosure); they are not written here and are not the source of any K05 value.

## 2. Completed section (append-ready)

```
## Record (2026-12-__): XC-02a/b/c, XC-03, XC-08 snapshot, XC-38

Sources: MidiGenesis-out (2b0788763) rc1-supp/endcheck-summary.txt (sha256
54529eef3bb367976fe022cc034e9fe6096869ad951f65be76abb0b13a246b23); rc1-supp/room.log (sha256
cb8abf0ab61569faf400049f1bab846a3aff354d44acf0c80261303a50a932b2, 401 lines); rp031/stage2/room.log end lines (sha256
b219b4337a1fd759b8d910c0156bd5999bd17c64128674918b6b9606bbbf1721); rc1-supp/songs/index.csv (cumulative over R-1..R-6,
sha256 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7, tracked since 235d633fa; no per-block copy
exists); K05 cell tallies from room.log start/end rc and plan.status tokens (aisong) and from cells.jsonl row counts,
distinct prompt-seed ids and usage_complete with the line rc and "fails" count (bench), never from cells.jsonl status;
the A2 reconciliation adopted in rulings 2026-12-10 §20.2; agents-1210b/b28 (stage 1 wire sum). Reserved: the research
share holds 0.137250 and the ring 0.130600 (ring 0.147432 after R-3 P010) from before stage 1. These are the
pre-stage-1 holds of rulings §20.4 and §24, kept by the no-resend rule. They are the one ruled exception to "reserved 0"
in XC-02a, K07 and T4. Nothing else was reserved at any block end.

### XC-02a, stage 1 and stage 2 close (rulings §20.1, §20.4, §24)

Stage 1 | PASS | 02-ab 17:34:37 -> 04-c-P006 18:14:50 EST 12-09, 8 run folders, key-1 only | 01-connect rc 3 (keyfile.path_empty, 0 Claude requests) and P001 attempt 1 rc 2 (nothing sent), both 0 USD | spent 59.320934 -> 68.556782, delta 9.235848 = wire 9.235848 (228 dispatched, 228 results, 228 ok, 0 without result, 0 uncertain not resent) | ring 59.097536 -> 68.333384, gap 0.223398 unchanged | reserved: pre-stage-1 holds only (ring 0.130600 unchanged) | agents-1210b/b28 | research 2026-12-__ __:__ EST
Stage 2 | PASS | ended 2026-12-09 22:18:02 EST (var-a rc 0, rp031/stage2/room.log:254) | c2 rc 3 P001, P009, P021, P025: plan refused, 0 under ITT (1386e257b) | spent 68.556782 -> 130.396822, delta 61.840040 = wire 61.840040 (§20.2) | reserved: pre-stage-1 holds only (§20.4, §24) | checks read from room.log end lines as ruled in §20.1 | research 2026-12-__ __:__ EST

### XC-02b, fit log before R-1 (rulings §20.3)

Fit log | PASS (T2) | sent 2026-12-09 22:21 EST, cited in rc1-supp/room.log 22:21:17 (room.log:1) | S0 130.396822 | R0 = min(370.00, 499.00 - S0) = 368.603178 | CAPS 499.00 | reserve 50.00 | ranks R-1..R-6, none cut (308.20 + 50 = 358.20 <= R0) | allocations as F4 | protocol 943095e2f, blob 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | research 2026-12-__ __:__ EST

### XC-02c, per-block checks R-1..R-6 (rulings §20.1, §20.2; §3b, §4, §2b)

R-1 R1-B2B4 | PASS | 15/15 checks (K01-K15) | spent 130.396822 -> 138.981198 delta 8.584376 = wire 8.584376 | reserved after: pre-stage-1 holds only | cells 89 run / 1 failed (P022 s2, rc 3 under K02, usage-limit 400 on key-1, not resent) / 0 not run (cap) / 0 not started of 90 (room.log:3 seg1 64 incl. P022 s2; room.log:10 seg2 26; cells.jsonl 90 rows, 90 distinct prompt-seed cells, 1 with usage_complete false) | lock free 22:54:05 EST 12-09 (room.log:10, R-1 END CHECK CLEAN) | index.csv cumulative at R-6 end 4d979026…80d7 | key-1 -> key-2 once at P022 s2 (key-1 ring spent 135.753128, R1-B2B4.txt:64) | research 2026-12-__ __:__ EST
R-2 R2-A-low, R2-A-high-n6, R2-A-high | PASS | 17/17 checks (K01-K15, E1, E2) | spent 138.981198 -> 145.600990 delta 6.619792 = wire 6.619792 | reserved after: pre-stage-1 holds only | cells A-low 30 run / 0 failed / 0 not run (cap) / 0 not started of 30 (room.log:20 rc=0, :21 fails 0; cells.jsonl 30 rows, 30 distinct, usage_complete 30/30); A-high 30 / 0 / 0 / 0 of 30, n = 30 by E2 (room.log:26), of which 6 cells from the A-high-n6 line (room.log:24 rc=0, :25 fails 0; cells.jsonl 6 rows) replayed at 0 USD on the second line (room.log:29 rc=0, :30 fails 0; cells.jsonl 30 rows, 30 distinct, usage_complete 30/30; checkpoint 53 answers - wire 44 fresh dispatches = 9 replayed requests = n6's 9 dispatches) | lock free 23:24:13 EST 12-09 (room.log:31; END CLEAN 23:24:26, :32) | index.csv cumulative 4d979026…80d7 | research 2026-12-__ __:__ EST
R-3 R3-C3-P001..P030 | PASS | 18/18 checks (K01-K15, S1, S2, S3); K07 under amended K07 (15394c207): ring reserved +0.016832 tied to P010's listed 503 | spent 145.600990 -> 162.468310 delta 16.867320 = wire 16.867320 | reserved after: pre-stage-1 holds plus the P010 0.016832 | cells 28 run / 2 failed / 0 not run (cap) / 0 not started of 30 (room.log:35-135: 30 distinct start lines, 30 distinct end lines; 28 rc=0; P017 rc=3 plan.status=refused, :89, failed under ITT; P010 rc=3 plan.status=proposed, :63, route failure after the plan (HTTP 503 on call 10, :66; fails 1), nothing resent (:65-66); P010 is the plan realised offline in the main analysis and a route failure in the route-completion rate, rulings §20.6) | lock free 00:24:44 EST 12-10 (room.log:136; END CLEAN 00:24:46, :137) | index.csv cumulative 4d979026…80d7 | research 2026-12-__ __:__ EST
R-4 R4-Clow, R4-Chigh P001..P030 | PASS | 21/21 checks (K01-K15, E1, E2, S1-S4); C-low 11 plan-refused briefs failed under ITT (rulings §4) | spent 162.468310 -> 190.821654 delta 28.353344 = wire 28.353344 | reserved after: as R-3 | cells C-low 30/30 and C-high 30/30 attempted (room.log:341); C-low 19 run / 11 failed / 0 not run (cap) / 0 not started of 30 (room.log:148-339: 30 distinct starts and ends; 19 rc=0; rc=3 plan.status=refused for P002 :158, P004 :171, P007 :189, P011 :214, P012 :224, P013 :228, P015 :241, P019 :266, P022 :288, P023 :292, P024 :302, the list of rulings line 39); C-high 30 run / 0 / 0 / 0 of 30 (room.log:151-336: 30 distinct starts and ends, all rc=0) | lock free 04:15:10 EST 12-10 (room.log:340; END CLEAN 04:15:12, :341) | index.csv cumulative 4d979026…80d7 | research 2026-12-__ __:__ EST
R-5 R5-D2 + R5-D2-rank | PASS | 16/16 checks (K01-K15, D1; D1 audited 08:27:51-08:27:54 EST 12-10, rulings §3b) | spent 190.821654 -> 211.016974 delta 20.195320 = wire 20.195320 | reserved after: as R-3 | cells 300 run / 0 failed / 0 not run (cap) / 0 not started of 300 (room.log:344 start 04:15:15, :345 end rc=0 05:59:04, :346 fails 0; cells.jsonl 300 rows, 300 distinct prompt-seed cells, usage_complete 300/300; wire 300 dispatch / 300 result) | lock free 05:59:05 EST 12-10 after the paid line (room.log:347; D1 rank offline afterwards) | index.csv cumulative 4d979026…80d7 | open evidence item: D1 binary hash and exact command line from the lead (§20.9 (c), REG open 2); changes no check | research 2026-12-__ __:__ EST
R-6 R6-C4-P001..P015 | PASS | 18/18 checks (K01-K15, S1, S2, S3; rulings §2b) | spent 211.016974 -> 219.371478 delta 8.354504 = wire 8.354504 | reserved after: as R-3 | cells 14 run / 1 failed (P001 rc=3 plan.status=refused, room.log:353, failed under ITT) / 0 not run (cap) / 0 not started of 15 (room.log:352-396: 15 distinct starts and ends, 14 rc=0; last end P015 rc=0 06:23:03, :396) | lock free 06:23:04 EST 12-10 (room.log:397; END CLEAN 06:23:07, re-hash 46/46, :398) | index.csv 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7 | research 2026-12-__ __:__ EST

K14 for every block: R-1..R-6 all ended before the quiet window, which is on Sunday after the paid lane's last line
(BLK standing-GO amendment; rulings §37). No block line can fall inside it.

### XC-03, released room and "last evidence line has ended" (rulings §2b, §20.2, §24)

XC-03 | DONE | research's last evidence line, R-6 (R6-C4-P001..P015), ended 2026-12-10 06:23:03 EST (room.log:396) | spend-total R6-C4-P015-spend-after.json (sha256 90f353ce…1361): research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | CAPS 499.00 | room released under deviation item 37: 499.00 - 219.371478 - 0.137250 = 279.491272 USD (replaces 279.628522, §2b) | sentinel 499.00 written 08:22:19 EST (room.log:401) | research share unchanged at 219.371478 at 11:53:04 EST 12-10 (midi/M6a/after-lofi-1-s8.json) | RR (item 45), T1b (item 44), T2 (item 43) and lane O are exploratory, not evidence lines, and reopen no evidence line | research 2026-12-__ __:__ EST

### XC-08 snapshot, evidence spend (rulings §20.2; A2 sections 2-3)

<the XC-08 line of agents-1210b/b53 §2>

### XC-38, quiet-window list (rulings §5, §37)

XC-38 | DONE | K14, T1, T5 and section 7.0 step 6 now name the Sunday window with six runs: E06, E29, E41, E46, E49, then E15 attempt 4 | E04 runs in the normal queue (operator.log 08:54:41; rulings §19, §37); the 11:30:14 "same HOLD (E29 E04)" line awaits the lead's one-line placement note (B49 C2) | research 2026-12-__ __:__ EST
```

## 3. Source per value

All RL lines are rc1-supp/room.log, sha256 cb8abf0ab61569faf400049f1bab846a3aff354d44acf0c80261303a50a932b2.

### 3.1 K05 values filled here

| Block | Value | Source (file, line, sha256) |
|---|---|---|
| R-2 A-low | 30 run, 0 failed | RL:17 start 22:54:54, RL:20 `end rc=0` 23:03:21, RL:21 `fails 0`; C-AL 30 rows, 30 distinct prompt-seed, usage_complete true 30 (2958935c…8cb0); W-AL 59 dispatch = 59 result (e9e3f8e7…f343) |
| R-2 A-low | 0 not run, 0 not started | rc=0 line, 30 of `--prompts 30 --seeds 1` (RL:17) present in C-AL; no cap or room stop line between RL:17 and RL:22 |
| R-2 A-high | 30 run, 0 failed, 0/0 | RL:23-25 (n6 start, `end rc=0` 23:07:04, `fails 0`); RL:26 E2 n = 30, "logged before cell 7"; RL:28 start 23:07:10, RL:29 `end rc=0` 23:23:54, RL:30 `fails 0`; C-N6 6 rows (82338a0a…5c29); C-AH 30 rows, 30 distinct, usage_complete true 30 (c0eecd92…5e59) |
| R-2 A-high | 6 replayed at 0 USD | K-AH 53 dispatch / 53 answer (988f242d…c684) minus W-AH 44 fresh dispatches (8786efe0…61c0) = 9 requests = W-N6 9 dispatches (1b5432dd…2561); BLK K04 "6 on the second A-high line" |
| R-3 | 28 run | RL:35-135 grep -o tokens: 30 `start` (30 distinct), 30 `end` (30 distinct), 28 `rc=0 plan.status=proposed` |
| R-3 | 2 failed | RL:89 `R3-C3-P017 end rc=3 plan.status=refused`; RL:63 `R3-C3-P010 end rc=3 plan.status=proposed` (fails 1), RL:65 STOP, nothing resent, RL:66 lead line HTTP 503 on call 10; RUL §20.6 (lines 241-250) |
| R-3 | 0 not run, 0 not started | 30 distinct start lines for P001..P030 in RL:35-135 |
| R-4 C-low | 19 run, 11 failed | RL:148-339: 30 distinct starts and ends; 19 `rc=0 plan.status=proposed`; 11 `rc=3 plan.status=refused` at RL:158, 171, 189, 214, 224, 228, 241, 266, 288, 292, 302 (P002, P004, P007, P011, P012, P013, P015, P019, P022, P023, P024); same 11 as RUL line 39 |
| R-4 C-high | 30 run, 0 failed | RL:151-336: 30 distinct starts and ends, 30 `rc=0 plan.status=proposed` |
| R-4 | 0 not run, 0 not started | RL:341 "C-low 30/30 C-high 30/30" and 30 distinct starts per arm |
| R-5 | 300 run, 0 failed, 0/0 | RL:344 start 04:15:15 (`--prompts 30 --seeds 11,12,13...`, truncated at 260 chars in the read), RL:345 `end rc=0` 05:59:04, RL:346 `fails 0`; C-D2 300 rows, 300 distinct prompt-seed, usage_complete true 300 (3b3c34f6fae047b51c60d083e7680dfff77f070f28102933db42b7ab84dfc82e); W-D2 300 dispatch = 300 result (b2554a4d…eb45) |
| R-6 | 14 run, 1 failed, 0/0 | RL:352-396: 15 distinct starts and ends; 14 `rc=0 plan.status=proposed`; RL:353 `R6-C4-P001 end rc=3 plan.status=refused` |

R-1's existing tally was re-checked: RL:3 "64/90 cells ran (P001-P021 x seeds 2,3,4 + P022 s2)" (21 x 3 + 1 = 64),
RL:10 "seg2 rc=0 (26 cells, P022 s2 kept as recorded failure, not resent)"; C-R1 90 rows, 90 distinct prompt-seed
cells, usage_complete false on 1 row (712d11fb…7ba3). 64 + 26 = 90 = 89 run + 1 failed. Unchanged.

### 3.2 Lock-free times and room.log line numbers cited in C12 (all checked)

| C12 citation | room.log line as read | Result |
|---|---|---|
| R-1 room.log:3 seg1 64 incl. P022 s2 | RL:3 `22:37:14 R-1 end rc=3: 64/90 cells ran (... + P022 s2)` | correct |
| R-1 lock free 22:54:05, room.log:10, END CHECK CLEAN | RL:10 `22:54:05 R-1 END CHECK CLEAN: seg2 rc=0 (26 cells ...) ... LOCK FREE 22:54:05 EST` | correct |
| R-2 lock free 23:24:13, :31 | RL:31 `2026-12-09 23:24:13 EST lock free R-2 end` | correct |
| R-2 END CLEAN 23:24:26, :32 | RL:32 `2026-12-09 23:24:26 EST R-2 END CLEAN; re-hash 46/46` | correct |
| R-3 lock free 00:24:44, :136 | RL:136 `2026-12-10 00:24:44 EST lock free R3 end` | correct |
| R-3 END CLEAN 00:24:46, :137 | RL:137 `2026-12-10 00:24:46 EST R3 END CLEAN; re-hash 46/46` | correct |
| R-4 lock free 04:15:10, :340 | RL:340 `2026-12-10 04:15:10 EST lock free R-4 end` | correct |
| R-4 END CLEAN 04:15:12, :341, C-low 30/30 C-high 30/30 | RL:341 `2026-12-10 04:15:12 EST R-4 END CLEAN; C-low 30/30 C-high 30/30; re-hash 46/46` | correct |
| R-5 lock free 05:59:05, :347 | RL:347 `2026-12-10 05:59:05 EST lock free after R5-D2 paid line` | correct |
| R-6 lock free 06:23:04, :397 | RL:397 `2026-12-10 06:23:04 EST lock free R6 end` | correct |
| R-6 END CLEAN 06:23:07, re-hash 46/46, :398 | RL:398 `2026-12-10 06:23:07 EST R6 END CLEAN; re-hash 46/46` | correct |
| XC-03 sentinel 08:22:19, room.log:401 | RL:401 `2026-12-10 08:22:19 EST SENTINEL research 499.00 written by lead ...` | correct |
| XC-02b room.log 22:21:17 | RL:1 `22:21:17 R-1 start (research T2 PASS 22:21)` | correct; line number :1 added |
| XC-03 R-6 ended 06:23:03 | RL:396 `2026-12-10 06:23:03 EST R6-C4-P015 end rc=0` | correct; line number :396 added |
| R-1 R1-B2B4.txt:64 key-1 135.753128 | R1T:64 `... "key-1" -> "key-2" (credit_exhausted). Spent: key-1 135.753128 USD ...` (6f734fec…3319) | correct |
| Stage 2 ended 22:18:02 (var-a rc 0) | S2RL:254 `22:18:02 var-a end rc=0` (b219b433…1721) | correct; line number :254 added |
| ECS sha256, IDX sha256 and 161 rows, SP15 sha256 prefix | recomputed (table 1); IDX 162 lines with header | all equal to C12 |

No cited time or line number was wrong.

## 4. Notes for research

1. **R-3 P010's K05 class is research's call.** K05 says failed = "rc 3 under K02", and K02 allows rc 3 only for a
   refused plan. P010 is rc 3 with plan `proposed` (route failure after the plan, HTTP 503), so it is not "rc 3 under
   K02"; the line stopped there as K02 requires, and the block passed under amended K07 (RUL line 207). It is counted
   here as failed (a cell that did not complete its route), with §20.6's analysis rule named beside it. If research
   prefers "28 run + 1 failed + 1 route failure (rc 3, plan proposed)", the sum is still 30.
2. **R-2's n6 line.** The six A-high-n6 cells are the first six A-high cells replayed from one checkpoint (BLK §2,
   K04), so they are counted once, inside A-high's 30, not as a third group.
3. **Bench "run".** For bench lines (R-1, R-2, R-5) "run" means the cell has a cells.jsonl row on an rc 0 line with
   usage_complete true and the line's "fails 0". It says nothing about the song.
4. **Disclosure (agent glimpse).** Before noticing that the cells.jsonl `"status"` field is not a process field, this
   agent tallied its values (`grep -o '"status":"[^"]*"' | uniq -c`) for R1-B2B4, R1-B2B4-seg1-copy, R2-A-low,
   R2-A-high-n6, R2-A-high and R5-D2. The tallies (counts of two values per folder, no cell ids) are not recorded in
   any file and were not used. The room.log aisong end lines also carry an "S2 truncated/failed role results=N" token,
   seen while reading RL:338-396 for line numbers; not used. Both go to the disclosure register as one agent-glimpse
   item if research rules them in scope.

## 5. Blanks left

None of the K05 tallies. Still open, as in b53: research's sign-off dates and times on every line (`2026-12-__ __:__`),
the XC-08 line to paste from b53 §2, and XC-38's K14 replacement row (b53 line 211-212).
