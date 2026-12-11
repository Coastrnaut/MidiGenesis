# T2 analysis (MIDI lane exploratory study T2 on unfrozen build 8555d5e46; not evidence)

Root folder: `T2`. Order file sha256 7438a6cc8cdb2e293355d937fff78be914dda3b68165ba90aa46314733d46fe7 (LF-normalised 7438a6cc8cdb2e293355d937fff78be914dda3b68165ba90aa46314733d46fe7).
Complete blocks: 6 (tokens estimand: 5). Incomplete blocks: 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24. Bootstrap: random.Random(20261209), 10000 resamples of complete blocks, nearest-rank 5th/95th percentiles.

## T2-T1. Per cell (complete blocks; `all` columns over every analysable row)

| Cell (tokens, turns) | Rows planned | Analysable | Complete blocks | Songs committed (all) | Plan refused | f undefined | Role loops | Failed loops | of which tool_input / truncated / loop_limit / budget.tokens / reduced cap | Mean f | Mean h | Mean approvals | Billed USD mean (max) | Billed USD all rows | Booked not billed USD | Wall time mean (s) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| (400, 4) | 24 | 6 | 6 | 6 (6) | 0 | 0 | 41 | 40 | 31 / 2 / 7 / 0 / 0 | 0.9667 | 1.1667 | 1.0000 | 0.6802 (0.8364) | 4.0814 | 0.0000 | 123.3 |
| (400, 8) | 24 | 6 | 6 | 6 (6) | 0 | 0 | 51 | 47 | 33 / 4 / 10 / 0 / 0 | 0.9028 | 1.6667 | 1.5000 | 0.8410 (0.9536) | 5.0460 | 0.0000 | 139.6 |
| (1500, 4) | 24 | 6 | 6 | 6 (6) | 0 | 0 | 36 | 25 | 1 / 0 / 24 / 0 / 0 | 0.6667 | 4.0000 | 1.8333 | 0.7892 (0.8862) | 4.7354 | 0.0000 | 133.9 |
| (1500, 8) | 24 | 6 | 6 | 5 (5) | 1 | 1 | 34 | 11 | 3 / 0 / 8 / 0 / 0 | 0.3012 | 1.3333 | 1.1667 | 0.9112 (1.1474) | 5.4671 | 0.0000 | 153.8 |

Full-session request limits (rulings section 41; source 8555d5e46, each through min(literal, max(1024, role cap)) at role.cpp:346):
- lead composer: ctx.budget.maxOutputTokens (src/orchestration/lead_composer.cpp:542): 1024
- independent critic: criticDiffRequest(..., 800) (src/orchestration/independent_critic.cpp:189): 800
- melody hooks: roleRequestMaxTokens(budget, 600) (src/orchestration/melody_specialist.cpp:221): 600
- specialist commentary: roleRequestMaxTokens(budget, 400) (src/orchestration/specialist_util.cpp:144): 400
- theorist: roleRequestMaxTokens(budget, 400) (src/orchestration/theorist.cpp:443): 400

Per cell: full-session values (with run max_tokens 8192; the plan limit is each song's first dispatch); below-cap dispatches that are full-session values (not counted); reduced-cap values (counted), all analysable rows:
- (400, 4): full [400, 600, 800, 1024, 8192]; below cap, not counted none; reduced none
- (400, 8): full [400, 600, 800, 1024, 8192]; below cap, not counted none; reduced none
- (1500, 4): full [400, 600, 800, 1024, 1500, 8192]; below cap, not counted none; reduced none
- (1500, 8): full [400, 600, 800, 1024, 1500, 8192]; below cap, not counted none; reduced none

## T2-T2. Estimands

| Estimand | n blocks | Estimate | 90% bootstrap ( lo , hi ) | Favourable direction |
|---|---|---|---|---|
| Tokens effect on f (400 minus 1500) | 5 | 0.4508 | ( 0.3196 , 0.5819 ) | > 0 |
| Turns effect on h (4 minus 8) | 6 | 1.0833 | ( 0.5000 , 1.8333 ) | > 0 |
| Turns effect on approvals (8 minus 4) | 6 | -0.0833 | ( -1.0000 , 0.8333 ) | > 0 |
| Sensitivity: tokens effect, f without reduced caps | 5 | 0.4508 | (point only) | > 0 |

## T2-T3. Decision rules

| Rule | Threshold | Value | Holds? |
|---|---|---|---|
| Mean f at 1500 | <= 0.30 | 0.4839 | no |
| Tokens effect lower bound | > 0 | 0.3196 | yes |
| Completed songs 1500 vs 400 | >= 400 - floor(2n/24) | 11 vs 12 - 0 | no |
| Mean USD/song 1500 / 400 | <= 2 | 0.8502 / 0.7606 = 1.1178 | yes |
| Tokens positive | all four above | | no |
| Turns: h interval excludes 0 (fav.) | lo > 0 | ( 0.5000 , 1.8333 ) | yes |
| Turns: approvals interval excludes 0 (fav.) | lo > 0 | ( -1.0000 , 0.8333 ) | no |
| Turns positive; k* | both above | k* = 4 | no |

## T2-T4. Incomplete blocks and missing rows

| Block | Row | Cell | Reason | Attempts found |
|---|---|---|---|---|
| 7 | 25 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 7 | 26 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 7 | 27 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 7 | 28 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 8 | 29 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 8 | 30 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 8 | 31 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 8 | 32 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 9 | 33 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 9 | 34 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 9 | 35 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 9 | 36 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 10 | 37 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 10 | 38 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 10 | 39 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 10 | 40 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 11 | 41 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 11 | 42 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 11 | 43 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 11 | 44 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 12 | 45 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 12 | 46 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 12 | 47 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 12 | 48 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 13 | 49 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 13 | 50 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 13 | 51 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 13 | 52 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 14 | 53 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 14 | 54 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 14 | 55 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 14 | 56 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 15 | 57 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 15 | 58 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 15 | 59 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 15 | 60 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 16 | 61 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 16 | 62 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 16 | 63 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 16 | 64 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 17 | 65 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 17 | 66 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 17 | 67 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 17 | 68 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 18 | 69 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 18 | 70 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 18 | 71 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 18 | 72 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 19 | 73 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 19 | 74 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 19 | 75 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 19 | 76 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 20 | 77 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 20 | 78 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 20 | 79 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 20 | 80 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 21 | 81 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 21 | 82 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 21 | 83 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 21 | 84 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 22 | 85 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 22 | 86 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 22 | 87 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 22 | 88 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 23 | 89 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 23 | 90 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 23 | 91 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 23 | 92 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 24 | 93 | (400, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 24 | 94 | (1500, 4) | no folder (not run: cut, time stop or reserve limit) | none |
| 24 | 95 | (1500, 8) | no folder (not run: cut, time stop or reserve limit) | none |
| 24 | 96 | (400, 8) | no folder (not run: cut, time stop or reserve limit) | none |

Songs with undefined f (0 role loops; left out of the tokens estimand only, T2-1): row 13

## T2-T5. Per block log (from result.json; preceding MIDI batch and key are in T2-run.log)

| Block | Rows | Attempt folders used | Row end times (utc) | Complete |
|---|---|---|---|---|
| 1 | 1-4 | lofi-1_s1_t400_k4, lofi-1_s1_t400_k8, lofi-1_s1_t1500_k8-a2, lofi-1_s1_t1500_k4-a2 | 2026-12-10T15:44:30.258Z, 2026-12-10T15:46:45.202Z, 2026-12-10T15:59:34.353Z, 2026-12-10T16:01:58.199Z | yes |
| 2 | 5-8 | lofi-1_s2_t400_k4-a2, lofi-1_s2_t400_k8-a2, lofi-1_s2_t1500_k4-a2, lofi-1_s2_t1500_k8-a2 | 2026-12-10T16:03:58.463Z, 2026-12-10T16:06:13.279Z, 2026-12-10T16:08:23.198Z, 2026-12-10T16:11:10.373Z | yes |
| 3 | 9-12 | pop-1_s1_t400_k8-a2, pop-1_s1_t400_k4-a2, pop-1_s1_t1500_k8-a2, pop-1_s1_t1500_k4-a2 | 2026-12-10T16:13:43.454Z, 2026-12-10T16:15:48.323Z, 2026-12-10T16:18:50.000Z, 2026-12-10T16:21:16.837Z | yes |
| 4 | 13-16 | pop-1_s2_t1500_k8-a2, pop-1_s2_t400_k4-a2, pop-1_s2_t1500_k4-a2, pop-1_s2_t400_k8-a2 | 2026-12-10T16:22:37.279Z, 2026-12-10T16:24:45.976Z, 2026-12-10T16:27:31.735Z, 2026-12-10T16:30:00.278Z | yes |
| 5 | 17-20 | house-1_s1_t1500_k8-a2, house-1_s1_t1500_k4-a2, house-1_s1_t400_k4-a2, house-1_s1_t400_k8-a2 | 2026-12-10T16:32:58.433Z, 2026-12-10T16:35:00.133Z, 2026-12-10T16:37:09.847Z, 2026-12-10T16:39:39.917Z | yes |
| 6 | 21-24 | house-1_s2_t1500_k4-a2, house-1_s2_t400_k4-a2, house-1_s2_t1500_k8-a2, house-1_s2_t400_k8-a2 | 2026-12-10T16:41:58.978Z, 2026-12-10T16:44:23.722Z, 2026-12-10T16:47:15.581Z, 2026-12-10T16:49:50.939Z | yes |
| 7 | 25-28 | -, -, -, - | -, -, -, - | no |
| 8 | 29-32 | -, -, -, - | -, -, -, - | no |
| 9 | 33-36 | -, -, -, - | -, -, -, - | no |
| 10 | 37-40 | -, -, -, - | -, -, -, - | no |
| 11 | 41-44 | -, -, -, - | -, -, -, - | no |
| 12 | 45-48 | -, -, -, - | -, -, -, - | no |
| 13 | 49-52 | -, -, -, - | -, -, -, - | no |
| 14 | 53-56 | -, -, -, - | -, -, -, - | no |
| 15 | 57-60 | -, -, -, - | -, -, -, - | no |
| 16 | 61-64 | -, -, -, - | -, -, -, - | no |
| 17 | 65-68 | -, -, -, - | -, -, -, - | no |
| 18 | 69-72 | -, -, -, - | -, -, -, - | no |
| 19 | 73-76 | -, -, -, - | -, -, -, - | no |
| 20 | 77-80 | -, -, -, - | -, -, -, - | no |
| 21 | 81-84 | -, -, -, - | -, -, -, - | no |
| 22 | 85-88 | -, -, -, - | -, -, -, - | no |
| 23 | 89-92 | -, -, -, - | -, -, -, - | no |
| 24 | 93-96 | -, -, -, - | -, -, -, - | no |
