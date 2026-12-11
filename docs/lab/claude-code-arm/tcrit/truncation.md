# T-crit A: truncated API answers, joined to line, cell, role, attempt, recovery and song outcome

Written 2026-12-11 (EST) by a read-only research agent. Offline and doc-only: no provider call, no binary run for this
part, nothing committed. Holdout paths were never opened, listed or hashed.

**Inputs.** `../paired/cell-inventory.tsv` (sha256 `5d2134bb…5f49`, 3,086 cells) gives every cell's folder. Records were
read from MidiGenesis-out at `25b624862`: each lane's `wire.jsonl` (dispatch and result events), `checkpoint.jsonl`
and `cells.jsonl`, and each aisong folder's `result.json`. **Output:** `truncation-join.tsv` (sha256 `f4de9f43…d433`,
23,599 rows, 6.6 MB), one row per recorded API result with a stop_reason, in the inventory's cells (attempts and
replays the inventory leaves out are not added; see §6). The join script is kept outside the repository (scratchpad
`join.py`, sha256 `40c78b38…26ed1`); its rules are in §1.

**Definition used throughout (the closeouts' own).** A truncated answer is a wire result row with `stop_reason`
`max_tokens` (exploratory-closeouts.md:82-86). The rows that also failed (`ok` false, `failure_code`
`response.truncated`) are a subset, shown beside it. Register item 10 and the RP-031 ruling (fcb838c67) count **only**
that subset. So two definitions are in use; §3 keeps each line on the definition its own record used.

## 1. How each request was joined

| Record type | Lines | Cell | Role | Request index, recovery |
|---|---|---|---|---|
| aisong (`result.json` + `wire.jsonl` in the cell folder) | R-3, R-4, R-6, RR-3, RR-5, M*, T2, O, P2, P5, P1, RP031 arms c/c2 | the folder | first `plan.provenance.requestDigests` results = `plan_composer`; the rest are given to roles in `generation.role_order`, each taking `generation.per_role_calls[role]` consecutive results | position in the cell; calls left in the same role after it; plan attempts left after it; the role's entry in `generation.tool_loop_failures` |
| bench (lane `wire.jsonl` + `checkpoint.jsonl`) | R-1, R-2, R-5, RR-1, RR-2, RR-4, P3, RR-6B, T1, T1b*, RP031 bench arms, X38-MG286 | request_id -> checkpoint key `arm|prompt|seed#n`; else the checkpoint dispatch within 3 s before the wire dispatch; else (no checkpoint) position in `cells.jsonl` | the arm (`bench-direct-mgl` or `bench-tool-agent`); bench cells have no roles | request number within the cell and requests left after it |
| x38 fullsong / production | X38-MG375, X38-MG642 | the run folder | the checkpoint worker key (`arpeggio@97-104`) via request_id | none |

Checks that held: for all 829 aisong cells, wire results = plan attempts + sum(per_role_calls) (0 mismatches), and
every role block starts at a dispatch with `turns` = 1 (0 violations; for tools-off lines O, P2, P1 every dispatch
has `turns` 1, so this check is empty there). For tool roles the role blocks also line up with the dispatches'
`system_chars` (for example 846/842 harmonic_analyst, 845/849 rhythmic_analyst, 1206 music_theorist), seen by hand on
RR-3-P002, P1 r001 and RP031 04-c-P001. The role assignment is still an inference from counts and order: the wire log
names no role (`target` is `MG-607/aisong/claude` for every request).

## 2. Reconciliation with the closeouts and the inventory

- Every closeout count is reproduced from the wire logs: RR-3 89 (2 ok=false), RR-4 1 (1), RR-5 84 (4), O 15 (7),
  P2 59 (18), T1b L5 2 (1), L6 1 (1), P42@6 1 (0), and 0 on RR-1, RR-2, T1b L1-L4, P3, RR-6B, P41@6, P41@12, P5
  (exploratory-closeouts.md:131, :154, :187, :219, :313, :426; closeout-nonwriter-check.md R-09).
- Register item 10's ok=false subset is reproduced: R-3 5, R-4 27, R-6 1, RP031 stage 2 6 (rc1-disclosure-register.md:551-560).
  RP031 stage 1: 17 rows, all ok=true (b28-rp031-stage1-wire-sum.md:59).
- **The inventory undercounts by 3** (1,518 vs 1,521): T1 `claude-tools|P019|s2`, T1b-L5 `claude-tools|P023|s4` and
  P42@6 `claude-tools|P010|s42` each have one ok=true result that stopped at max_tokens (output 8,192 of 8,192). The
  checkpoint records these as `failed` with `response.tool_input` and no request_id, so neither the cells' `stop_reasons`
  nor the checkpoint answers show them. All three cells are already `failed`, so the samples' `difficult` flag does
  not change; the inventory's `max_tokens` column for those three cells does (0 -> 1).

## 3. Rates with the original denominators

Each closeout counts truncated rows and states the line's dispatched requests ("out of N dispatched requests, all
attempts") and planned cells. No closeout states a truncation rate; the rates below are count / that denominator.

| Line | Truncated rows (ok=false) | Closeout denominator: dispatched (source) | Rows / dispatched | Cells with >=1 / planned | Truncation-caused song failures / planned |
|---|---|---|---|---|---|
| RR-1 | 0 | 399 (CO:105) | 0.00% | 0 / 120 | 0 |
| RR-2 | 0 | 120 (CO:106) | 0.00% | 0 / 60 | 0 |
| RR-3 | 89 (2) | 679 (CO:135) | 13.11% | 28 / 30 = 93.3% | 0 / 30 (both failed briefs were plan refusals with no truncation, CO:128) |
| RR-4 | 1 (1) | 300 (CO:136) | 0.33% | 1 / 300 | 1 / 300 (P010 s30: the one answer truncated, no MGL found) |
| RR-5 | 84 (4) | 654 (CO:136) | 12.84% | 27 / 30 = 90.0% | 0 / 30 (the 3 failed briefs were plan refusals, CO:128) |
| T1b L1 / L2 / L3 / L4 | 0 | 154 / 167 / 156 / 145 (CO:164-165, :469) | 0.00% | 0 / 30 each | 0 |
| T1b L5 | 2 (1) | 157 (CO:165) | 1.27% | 2 / 30 | 2 / 30 (P010 response.truncated; P023 labelled response.tool_input) |
| T1b L6 | 1 (1) | 169 = 117 + 52 (CO:165-166) | 0.59% | 1 / 30 | 1 / 30 |
| P3 | 0 | 823 (CO:195) | 0.00% | 0 / 240 | 0 |
| RR-6B | 0 | 84 (CO:223) | 0.00% | 0 / 42 sent | 0 |
| P41@6 / P41@12 | 0 | 148 / 145 (CO:224) | 0.00% | 0 / 30 | 0 |
| P42@6 | 1 (0) | 103 (CO:225) | 0.97% | 1 / 22 sent | 1 / 22 (labelled response.tool_input) |
| O | 15 (7) | 1,322 (CO:316) | 1.13% | 15 / 80 | 15 / 80 = 18.75% (all 15 plan-phase; CO:306 "rc 3 stops 15" = 7 response.truncated + 8 provider.max_tokens) |
| P2 | 59 (18) | 1,859 (CO:429) | 3.17% | 59 / 150 | 57 / 150 = 38.0% (57 plan-phase, CO:422; the other 2 rows are role answers in kept songs) |
| P5 | 0 | 118 (CO:379) | 0.00% | 0 / 6 | 0 |
| RP031 stage 1 | 17 (0) | 228 dispatched (b28:74) | 7.46% | 6 of the 6 arm-C briefs (b28:59-60) | 0 |
| RP031 stage 2 | 158 (6) | none stated; register item 10 counts only the 6 | - | - | 0 |
| R-3 / R-4 / R-6 | 88 (5) / 151 (27) / 48 (1) | none stated; S2 counts per brief "as a number only" (rc1-supplement-block-checks.md:116); item 10 counts only the ok=false subset | - | - | 0 (every truncated brief ended rc 0, REG:557-558) |

CO = `docs/lab/research-review-audit/lanes/exploratory-closeouts.md` at 06a04906e. The closeouts' "planned" for O
and P2 is rows (cells). Where no denominator was stated, no rate is formed from it; the recount denominators are in
§5 and are new, not original.

Lines with no truncation figure in any closeout or register found by this search: M0, M1, M1c, M2, M3, M4, M6a, M6b,
T1, T2, X38 (all lines), and P1. P1 is a labelled scale reference, not a closeout, and its two segments P1-a (plan
`max_tokens` 8,192) and P1-b (16,384) must never be pooled into one rate (rc1-methods-draft.md:243-245). Counts only:
**P1-a 25 truncated plan answers in 73 cells (25 songs failed, plan provider_failed); P1-b 0 in 116 cells.**

## 4. Table A1: truncated rows per line, by phase, role and song outcome

Phase: `plan` = the plan composer call (limit 8,192, or 16,384 in P1-b); `role` = a specialist role call (limit 400 on
the frozen ring and the MIDI M lines; 400 or 1,500 on T2 by its `t400`/`t1500` factor; 4,096 on O, P2, P1 and P5, where
only 2 role calls ever truncated, both in P2); `bench` = a single-agent bench
request (limit 8,192). "Kept/failed" is the cell's song outcome in the inventory (aisong: a kept song; bench: status ok).

| Line | Requests joined | max_tokens rows | of them ok=false response.truncated | plan-phase | role-phase (400/1500/4096 limit) | bench | x38 | Cells (inventory) | Cells with >=1 | Trunc rows in kept songs | in failed songs | Rows with role unattributed |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| R-3 | 676 | 88 | 5 | 0 | 88 | 0 | 0 | 30 | 28 | 88 | 0 | 0 |
| R-4 | 1124 | 151 | 27 | 0 | 151 | 0 | 0 | 60 | 32 | 151 | 0 | 0 |
| R-6 | 331 | 48 | 1 | 0 | 48 | 0 | 0 | 15 | 14 | 48 | 0 | 0 |
| RR-3 | 679 | 89 | 2 | 0 | 89 | 0 | 0 | 30 | 28 | 89 | 0 | 0 |
| RR-5 | 654 | 84 | 4 | 0 | 84 | 0 | 0 | 30 | 27 | 84 | 0 | 0 |
| M0 | 49 | 10 | 2 | 0 | 10 | 0 | 0 | 2 | 2 | 10 | 0 | 0 |
| M1 | 46 | 14 | 1 | 0 | 14 | 0 | 0 | 2 | 2 | 14 | 0 | 0 |
| M1c | 477 | 130 | 31 | 7 | 123 | 0 | 0 | 28 | 28 | 123 | 7 | 0 |
| M2 | 395 | 96 | 18 | 7 | 89 | 0 | 0 | 24 | 24 | 89 | 7 | 0 |
| M3 | 657 | 169 | 25 | 9 | 160 | 0 | 0 | 40 | 38 | 160 | 9 | 0 |
| M4 | 657 | 164 | 37 | 9 | 155 | 0 | 0 | 40 | 37 | 155 | 9 | 0 |
| M6a | 22 | 6 | 0 | 0 | 6 | 0 | 0 | 1 | 1 | 6 | 0 | 0 |
| M6b | 408 | 96 | 18 | 0 | 96 | 0 | 0 | 19 | 18 | 96 | 0 | 0 |
| T2 | 613 | 80 | 9 | 1 | 79 | 0 | 0 | 24 | 16 | 79 | 1 | 0 |
| O | 1322 | 15 | 7 | 15 | 0 | 0 | 0 | 80 | 15 | 0 | 15 | 0 |
| P2 | 1859 | 59 | 18 | 57 | 2 | 0 | 0 | 150 | 59 | 2 | 57 | 0 |
| P5 | 118 | 0 | 0 | 0 | 0 | 0 | 0 | 6 | 0 | 0 | 0 | 0 |
| P1 | 5386 | 25 | 10 | 25 | 0 | 0 | 0 | 189 | 25 | 0 | 25 | 0 |
| RP031 | 1878 | 175 | 6 | 0 | 175 | 0 | 0 | 510 | 54 | 175 | 0 | 0 |
| X38-MG375 | 1562 | 15 | 0 | 0 | 0 | 0 | 15 | 6 | 3 | 15 | 0 | 1 |
| X38-MG642 | 9 | 1 | 1 | 0 | 0 | 0 | 1 | 1 | 1 | 0 | 1 | 1 |
| R-1 | 179 | 0 | 0 | 0 | 0 | 0 | 0 | 90 | 0 | 0 | 0 | 0 |
| R-2 | 112 | 0 | 0 | 0 | 0 | 0 | 0 | 66 | 0 | 0 | 0 | 0 |
| R-5 | 300 | 0 | 0 | 0 | 0 | 0 | 0 | 300 | 0 | 0 | 0 | 0 |
| RR-1 | 399 | 0 | 0 | 0 | 0 | 0 | 0 | 120 | 0 | 0 | 0 | 0 |
| RR-2 | 120 | 0 | 0 | 0 | 0 | 0 | 0 | 60 | 0 | 0 | 0 | 0 |
| RR-4 | 300 | 1 | 1 | 0 | 0 | 1 | 0 | 300 | 1 | 0 | 1 | 0 |
| P3 | 822 | 0 | 0 | 0 | 0 | 0 | 0 | 240 | 0 | 0 | 0 | 0 |
| RR-6B | 84 | 0 | 0 | 0 | 0 | 0 | 0 | 42 | 0 | 0 | 0 | 0 |
| T1 | 402 | 1 | 0 | 0 | 0 | 1 | 0 | 120 | 1 | 0 | 1 | 0 |
| T1b-L1 | 154 | 0 | 0 | 0 | 0 | 0 | 0 | 30 | 0 | 0 | 0 | 0 |
| T1b-L2 | 167 | 0 | 0 | 0 | 0 | 0 | 0 | 30 | 0 | 0 | 0 | 0 |
| T1b-L3 | 156 | 0 | 0 | 0 | 0 | 0 | 0 | 30 | 0 | 0 | 0 | 0 |
| T1b-L4 | 145 | 0 | 0 | 0 | 0 | 0 | 0 | 30 | 0 | 0 | 0 | 0 |
| T1b-L5 | 157 | 2 | 1 | 0 | 0 | 2 | 0 | 30 | 2 | 0 | 2 | 0 |
| T1b-L6 | 169 | 1 | 1 | 0 | 0 | 1 | 0 | 30 | 1 | 0 | 1 | 0 |
| T1b-ext-P41@6 | 148 | 0 | 0 | 0 | 0 | 0 | 0 | 30 | 0 | 0 | 0 | 0 |
| T1b-ext-P41@12 | 145 | 0 | 0 | 0 | 0 | 0 | 0 | 30 | 0 | 0 | 0 | 0 |
| T1b-ext-P42@6 | 103 | 1 | 0 | 0 | 0 | 1 | 0 | 22 | 1 | 0 | 1 | 0 |
| X38-MG286 | 615 | 0 | 0 | 0 | 0 | 0 | 0 | 199 | 0 | 0 | 0 | 0 |

Totals: 23,599 joined results, 1,521 truncated (225 of them ok=false `response.truncated`): 1,369 role answers, 130
plan answers, 6 bench requests, 16 X38 requests.

**A1 by role** (truncated rows):

| Line | plan_composer | harmonic_analyst | rhythmic_analyst | mix_texture_reviewer | music_theorist | transition_specialist | independent_critic | bench | x38 worker/unattributed |
|---|---|---|---|---|---|---|---|---|---|
| R-3 | 0 | 21 | 22 | 6 | 6 | 13 | 20 | 0 | 0 |
| R-4 | 0 | 30 | 29 | 16 | 19 | 28 | 29 | 0 | 0 |
| R-6 | 0 | 7 | 13 | 3 | 8 | 6 | 11 | 0 | 0 |
| RR-3 | 0 | 19 | 23 | 9 | 8 | 9 | 21 | 0 | 0 |
| RR-5 | 0 | 16 | 24 | 7 | 9 | 5 | 23 | 0 | 0 |
| M0 | 0 | 2 | 2 | 1 | 2 | 1 | 2 | 0 | 0 |
| M1 | 0 | 3 | 2 | 3 | 2 | 2 | 2 | 0 | 0 |
| M1c | 7 | 30 | 20 | 18 | 18 | 20 | 17 | 0 | 0 |
| M2 | 7 | 20 | 16 | 12 | 12 | 16 | 13 | 0 | 0 |
| M3 | 9 | 34 | 25 | 25 | 22 | 26 | 28 | 0 | 0 |
| M4 | 9 | 39 | 27 | 24 | 19 | 25 | 21 | 0 | 0 |
| M6a | 0 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 |
| M6b | 0 | 24 | 17 | 14 | 12 | 18 | 11 | 0 | 0 |
| T2 | 1 | 18 | 14 | 13 | 11 | 12 | 11 | 0 | 0 |
| O | 15 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| P2 | 57 | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 0 |
| P1 | 25 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| RP031 | 0 | 36 | 43 | 18 | 11 | 25 | 42 | 0 | 0 |
| X38-MG375 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 15 |
| X38-MG642 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| RR-4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| T1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| T1b-L5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 |
| T1b-L6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| T1b-ext-P42@6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| **All** | 130 | 300 | 278 | 170 | 160 | 209 | 252 | 6 | 16 |

Per role over all lines (truncated / all calls of that role): plan_composer 130 / 1,028 (12.6%), harmonic_analyst 300 /
2,938 (10.2%), rhythmic_analyst 278 / 2,932 (9.5%), independent_critic 252 / 2,571 (9.8%), transition_specialist 209 /
2,382 (8.8%), music_theorist 160 / 2,237 (7.2%), mix_texture_reviewer 170 / 2,682 (6.3%). These pool lines with
different limits and arms and are descriptive only.

**A1 by song outcome** (cells; "with trunc" = at least one truncated row in the cell):

| Line | Cells | kept | failed | Cells with trunc: kept / failed | Cells without trunc: kept / failed | Failed cells whose plan request was truncated |
|---|---|---|---|---|---|---|
| R-3 | 30 | 29 | 1 | 28 / 0 | 1 / 1 | 0 |
| R-4 | 60 | 49 | 11 | 32 / 0 | 17 / 11 | 0 |
| R-6 | 15 | 14 | 1 | 14 / 0 | 0 / 1 | 0 |
| RR-3 | 30 | 28 | 2 | 28 / 0 | 0 / 2 | 0 |
| RR-5 | 30 | 27 | 3 | 27 / 0 | 0 / 3 | 0 |
| M0 | 2 | 2 | 0 | 2 / 0 | 0 / 0 | 0 |
| M1 | 2 | 2 | 0 | 2 / 0 | 0 / 0 | 0 |
| M1c | 28 | 21 | 7 | 21 / 7 | 0 / 0 | 7 |
| M2 | 24 | 17 | 7 | 17 / 7 | 0 / 0 | 7 |
| M3 | 40 | 29 | 11 | 29 / 9 | 0 / 2 | 9 |
| M4 | 40 | 28 | 12 | 28 / 9 | 0 / 3 | 9 |
| M6a | 1 | 1 | 0 | 1 / 0 | 0 / 0 | 0 |
| M6b | 19 | 18 | 1 | 18 / 0 | 0 / 1 | 0 |
| T2 | 24 | 23 | 1 | 15 / 1 | 8 / 0 | 1 |
| O | 80 | 65 | 15 | 0 / 15 | 65 / 0 | 15 |
| P2 | 150 | 93 | 57 | 2 / 57 | 91 / 0 | 57 |
| P1 | 189 | 164 | 25 | 0 / 25 | 164 / 0 | 25 |
| RP031 | 510 | 170 | 340 | 54 / 0 | 116 / 340 | 0 |
| X38-MG375 | 6 | 6 | 0 | 3 / 0 | 3 / 0 | 0 |
| X38-MG642 | 1 | 0 | 1 | 0 / 1 | 0 / 0 | 0 |
| RR-4 | 300 | 60 | 240 | 0 / 1 | 60 / 239 | 0 |
| T1 | 120 | 89 | 31 | 0 / 1 | 89 / 30 | 0 |
| T1b-L5 | 30 | 21 | 9 | 0 / 2 | 21 / 7 | 0 |
| T1b-L6 | 30 | 29 | 1 | 0 / 1 | 29 / 0 | 0 |
| T1b-ext-P42@6 | 22 | 18 | 4 | 0 / 1 | 18 / 3 | 0 |

### Recovery after a truncation

- **Plan answers (130):** no plan attempt followed any of them (`later_plan_attempts` 0 in all 130). Every one ended
  the song as `plan.status` provider_failed. A truncated plan answer is therefore a song failure label in every
  aisong line where it occurs (O 15, P2 57, P1-a 25, M1c 7, M2 7, M3 9, M4 9, T2 1).
- **Role answers (1,369):** the role made no further call after 911 of them; after 458 it made 1-4 more calls (it had
  calls left in its tool loop, or a second loop). Of the 1,126 role runs recorded with `response.tool_input` in
  `tool_loop_failures`, all 1,126 contain a truncated call (0 without one): in these logs `response.tool_input` is a
  truncation label. 159 role runs had a truncated call and no recorded failure (153 ended on it). No role truncation
  changed a song outcome: every aisong song with only role truncations was kept (318 of the 670 kept aisong songs
  contain at least one truncated role answer; RR-3 28/28, RR-5 27/27, R-3 28/29, R-4 32/49, R-6 14/14, RP031 54/54,
  all M lines 118/118, T2 15/23, P2 2/93, O 0/65, P1 0/164, P5 0/6). Per register item 56 (as corrected 2026-12-11 by the lead's code trace) the role's model contribution was then discarded and the role fell back to Offline; notes are compiled from the plan before any role runs and were not replaced. (Superseded wording: the product then used its
  offline generator for that role's part without saying so, so these kept songs are not wholly model-written.) Note-level content is unaffected; role commentary, critique and proposals are.
- **Bench requests (6):** each was the cell's last request and each cell failed: RR-4 P010 (no MGL in the answer),
  T1b L5 P010 and L6 P010 (`response.truncated`), and T1 P019, T1b L5 P023, P42@6 P010, whose cell error says
  `response.tool_input` although the request stopped at max_tokens.

## 5. Sensitivity: by line x arm and by brief

Rates here use the recount denominators of this join (results joined, inventory cells, role calls) and are new.

| Line | Arm | Requests | max_tokens | rate per request % | Cells | Cells with >=1 | % cells | role calls (generation) | role-call rate % |
|---|---|---|---|---|---|---|---|---|---|
| R-3 | aisong-C3 | 676 | 88 | 13.0 | 30 | 28 | 93.3 | 637 | 13.8 |
| R-4 | aisong-Chigh | 704 | 149 | 21.2 | 30 | 30 | 100.0 | 668 | 22.3 |
| R-4 | aisong-Clow | 420 | 2 | 0.5 | 30 | 2 | 6.7 | 367 | 0.5 |
| R-6 | aisong-C4 | 331 | 48 | 14.5 | 15 | 14 | 93.3 | 312 | 15.4 |
| RR-3 | aisong | 679 | 89 | 13.1 | 30 | 28 | 93.3 | 641 | 13.9 |
| RR-5 | aisong | 654 | 84 | 12.8 | 30 | 27 | 90.0 | 612 | 13.7 |
| M0 | aisong | 49 | 10 | 20.4 | 2 | 2 | 100.0 | 47 | 21.3 |
| M1 | aisong | 46 | 14 | 30.4 | 2 | 2 | 100.0 | 44 | 31.8 |
| M1c | aisong | 477 | 130 | 27.3 | 28 | 28 | 100.0 | 441 | 27.9 |
| M2 | aisong | 395 | 96 | 24.3 | 24 | 24 | 100.0 | 369 | 24.1 |
| M3 | aisong | 657 | 169 | 25.7 | 40 | 38 | 95.0 | 612 | 26.1 |
| M4 | aisong | 657 | 164 | 25.0 | 40 | 37 | 92.5 | 610 | 25.4 |
| M6a | aisong | 22 | 6 | 27.3 | 1 | 1 | 100.0 | 21 | 28.6 |
| M6b | aisong | 408 | 96 | 23.5 | 19 | 18 | 94.7 | 387 | 24.8 |
| T2 | aisong | 613 | 80 | 13.1 | 24 | 16 | 66.7 | 589 | 13.4 |
| O | aisong-O | 1082 | 7 | 0.6 | 40 | 7 | 17.5 | 1036 | 0.0 |
| O | aisong-Omin | 240 | 8 | 3.3 | 40 | 8 | 20.0 | 192 | 0.0 |
| P2 | aisong-O | 1470 | 33 | 2.2 | 75 | 33 | 44.0 | 1381 | 0.1 |
| P2 | aisong-Omin | 389 | 26 | 6.7 | 75 | 26 | 34.7 | 294 | 0.0 |
| P5 | aisong-N | 21 | 0 | 0.0 | 3 | 0 | 0.0 | 18 | 0.0 |
| P5 | aisong-T | 97 | 0 | 0.0 | 3 | 0 | 0.0 | 94 | 0.0 |
| P1 | aisong | 5386 | 25 | 0.5 | 189 | 25 | 13.2 | 5155 | 0.0 |
| RP031 | aisong-c | 669 | 90 | 13.5 | 30 | 28 | 93.3 | 628 | 14.3 |
| RP031 | aisong-c2 | 628 | 85 | 13.5 | 30 | 26 | 86.7 | 587 | 14.5 |
| RP031 | claude-direct-mgl | 521 | 0 | 0.0 | 420 | 0 | 0.0 | 0 | 0.0 |
| RP031 | claude-tools | 60 | 0 | 0.0 | 30 | 0 | 0.0 | 0 | 0.0 |
| X38-MG375 | fullsong-claude-plan_only | 370 | 4 | 1.1 | 2 | 1 | 50.0 | 0 | 0.0 |
| X38-MG375 | fullsong-claude-tool_use | 618 | 11 | 1.8 | 2 | 2 | 100.0 | 0 | 0.0 |
| X38-MG375 | fullsong-local-plan_only | 178 | 0 | 0.0 | 1 | 0 | 0.0 | 0 | 0.0 |
| X38-MG375 | fullsong-local-tool_use | 396 | 0 | 0.0 | 1 | 0 | 0.0 | 0 | 0.0 |
| X38-MG642 | production-claude+qwen | 9 | 1 | 11.1 | 1 | 1 | 100.0 | 0 | 0.0 |
| RR-1 | claude-direct-mgl | 107 | 0 | 0.0 | 60 | 0 | 0.0 | 0 | 0.0 |
| RR-1 | claude-tools | 292 | 0 | 0.0 | 60 | 0 | 0.0 | 0 | 0.0 |
| RR-4 | claude-direct-mgl | 300 | 1 | 0.3 | 300 | 1 | 0.3 | 0 | 0.0 |
| P3 | claude-direct-mgl | 219 | 0 | 0.0 | 120 | 0 | 0.0 | 0 | 0.0 |
| P3 | claude-tools | 603 | 0 | 0.0 | 120 | 0 | 0.0 | 0 | 0.0 |
| T1 | claude-direct-mgl | 104 | 0 | 0.0 | 60 | 0 | 0.0 | 0 | 0.0 |
| T1 | claude-tools | 298 | 1 | 0.3 | 60 | 1 | 1.7 | 0 | 0.0 |
| T1b-L5 | claude-tools | 157 | 2 | 1.3 | 30 | 2 | 6.7 | 0 | 0.0 |
| T1b-L6 | claude-tools | 169 | 1 | 0.6 | 30 | 1 | 3.3 | 0 | 0.0 |
| T1b-ext-P42@6 | claude-tools | 103 | 1 | 1.0 | 22 | 1 | 4.5 | 0 | 0.0 |
| X38-MG286 | claude-direct-mgl | 144 | 0 | 0.0 | 56 | 0 | 0.0 | 0 | 0.0 |
| X38-MG286 | claude-tools | 86 | 0 | 0.0 | 25 | 0 | 0.0 | 0 | 0.0 |
| X38-MG286 | local-llm | 157 | 0 | 0.0 | 59 | 0 | 0.0 | 0 | 0.0 |
| X38-MG286 | local-llm-tools | 228 | 0 | 0.0 | 59 | 0 | 0.0 | 0 | 0.0 |

T2 by its role-limit factor (folder `_t400_` / `_t1500_`): role calls truncated 75 / 294 (25.5%) at 400 and 4 / 295
(1.4%) at 1,500. R-4 by arm: C-high 149 of 704 requests (role calls 22.3%) against C-low 2 of 420 (0.5%). So the
truncation rate is set mostly by the role limit and the arm setting, not by the brief.

**By brief, the four 30-brief frozen-ring aisong lines** (truncated rows / joined requests; RR-3 and RR-5 are the same
30 briefs, seed 1, one cell each):

| Brief | RR-3 trunc rows / requests | RR-5 | R-3 | R-6 | RR-3 song | RR-5 song |
|---|---|---|---|---|---|---|
| P001 | 0 / 2 | 2 / 24 | 5 / 24 | 0 / 2 | failed | kept |
| P002 | 2 / 25 | 3 / 25 | 3 / 24 | 3 / 24 | kept | kept |
| P003 | 3 / 26 | 2 / 24 | 3 / 25 | 2 / 25 | kept | kept |
| P004 | 5 / 25 | 2 / 26 | 3 / 25 | 3 / 25 | kept | kept |
| P005 | 3 / 23 | 2 / 25 | 4 / 22 | 5 / 20 | kept | kept |
| P006 | 2 / 24 | 3 / 24 | 2 / 25 | 2 / 24 | kept | kept |
| P007 | 3 / 22 | 4 / 22 | 5 / 22 | 4 / 24 | kept | kept |
| P008 | 3 / 22 | 2 / 24 | 3 / 24 | 4 / 23 | kept | kept |
| P009 | 3 / 25 | 3 / 25 | 4 / 22 | 4 / 23 | kept | kept |
| P010 | 3 / 25 | 3 / 25 | 2 / 10 | 2 / 25 | kept | kept |
| P011 | 0 / 2 | 2 / 25 | 3 / 24 | 4 / 23 | failed | kept |
| P012 | 3 / 25 | 3 / 24 | 2 / 23 | 2 / 25 | kept | kept |
| P013 | 4 / 23 | 0 / 2 | 2 / 24 | 4 / 24 | kept | failed |
| P014 | 3 / 22 | 6 / 21 | 3 / 25 | 5 / 22 | kept | kept |
| P015 | 2 / 25 | 2 / 25 | 3 / 22 | 4 / 22 | kept | kept |
| P016 | 2 / 24 | 4 / 23 | 2 / 25 | - | kept | kept |
| P017 | 3 / 25 | 5 / 26 | 0 / 2 | - | kept | kept |
| P018 | 4 / 23 | 3 / 25 | 0 / 26 | - | kept | kept |
| P019 | 4 / 24 | 3 / 23 | 4 / 23 | - | kept | kept |
| P020 | 2 / 25 | 4 / 23 | 2 / 24 | - | kept | kept |
| P021 | 4 / 24 | 4 / 22 | 4 / 23 | - | kept | kept |
| P022 | 4 / 25 | 4 / 24 | 2 / 25 | - | kept | kept |
| P023 | 4 / 23 | 4 / 24 | 3 / 22 | - | kept | kept |
| P024 | 3 / 25 | 3 / 23 | 4 / 24 | - | kept | kept |
| P025 | 7 / 26 | 0 / 2 | 3 / 23 | - | kept | failed |
| P026 | 1 / 25 | 2 / 25 | 4 / 24 | - | kept | kept |
| P027 | 3 / 24 | 0 / 2 | 4 / 23 | - | kept | failed |
| P028 | 6 / 21 | 4 / 24 | 3 / 24 | - | kept | kept |
| P029 | 1 / 25 | 2 / 22 | 3 / 23 | - | kept | kept |
| P030 | 2 / 24 | 3 / 25 | 3 / 24 | - | kept | kept |

**Brief spread on every line with truncations** (truncated rows per brief):

| Line | Briefs | Briefs with >=1 trunc | per-brief trunc rows min / median / max | top briefs (rows) |
|---|---|---|---|---|
| R-3 | 30 | 28 | 0 / 3.0 / 5 | P001 5, P007 5, P005 4 |
| R-4 | 30 | 30 | 3 / 5.0 / 7 | P021 7, P027 7, P001 6 |
| R-6 | 15 | 14 | 0 / 4 / 5 | P005 5, P014 5, P007 4 |
| RR-3 | 30 | 28 | 0 / 3.0 / 7 | P025 7, P028 6, P004 5 |
| RR-5 | 30 | 27 | 0 / 3.0 / 6 | P014 6, P017 5, P007 4 |
| M0 | 2 | 2 | 4 / 5.0 / 6 | lofi-1 6, pop-1 4 |
| M1 | 1 | 1 | 14 / 14 / 14 | house-1 14 |
| M1c | 10 | 10 | 3 / 14.5 / 21 | rock-1 21, reggae-1 18, folk-1 17 |
| M2 | 8 | 8 | 3 / 12.5 / 18 | idm-1 18, techno-1 18, rnb-1 14 |
| M3 | 20 | 19 | 0 / 10.0 / 13 | rnb-1 13, lofi-1 12, pop-1 12 |
| M4 | 20 | 20 | 1 / 9.5 / 13 | lofi-1 13, pop-1 13, house-1 12 |
| M6a | 1 | 1 | 6 / 6 / 6 | lofi-1 6 |
| M6b | 19 | 18 | 0 / 6 / 7 | house-1 7, dnb-1 6, folk-1 6 |
| T2 | 3 | 3 | 25 / 26 / 29 | pop-1 29, lofi-1 26, house-1 25 |
| O | 20 | 7 | 0 / 0.0 / 4 | funk-1 4, gospel-1 4, cinematic-1 2 |
| P2 | 75 | 38 | 0 / 1 / 2 | p2-001 2, p2-006 2, p2-011 2 |
| P1 | 189 | 25 | 0 / 0 / 1 | p1-0006 1, p1-0016 1, p1-0022 1 |
| RP031 | 30 | 29 | 0 / 5.5 / 10 | P013 10, P015 10, P027 10 |
| X38-MG375 | 1 | 1 | 15 / 15 / 15 | builtin-fullsong 15 |
| X38-MG642 | 1 | 1 | 1 / 1 / 1 | builtin-production 1 |
| RR-4 | 30 | 1 | 0 / 0.0 / 1 | P010 1, P001 0, P002 0 |
| T1 | 30 | 1 | 0 / 0.0 / 1 | P019 1, P001 0, P002 0 |
| T1b-L5 | 30 | 2 | 0 / 0.0 / 1 | P010 1, P023 1, P001 0 |
| T1b-L6 | 30 | 1 | 0 / 0.0 / 1 | P010 1, P001 0, P002 0 |
| T1b-ext-P42@6 | 22 | 1 | 0 / 0.0 / 1 | P010 1, P001 0, P002 0 |

Between-brief spread inside a line is small next to the line and limit effects: on RR-3 and RR-5 the per-brief count
is 1-7 for every brief that got past the plan (0 only where the plan was refused and no role ran), and the same brief's
count does not carry over between lines: Spearman rank correlation of per-brief counts over briefs whose plan passed in
both lines is 0.28 for RR-3 vs RR-5 (25 briefs), 0.00 for RR-3 vs R-3 (27) and -0.22 for RR-5 vs R-3 (26), one cell
per brief each, so a brief-level difficulty effect on truncation is not visible at this size.

## 6. Where the join fails or is weak

- **No role in the wire log.** For aisong the role is inferred (§1). The checks held on all 829 cells, but on the
  tools-off lines (O, P2, P1, P5) the `turns` check is empty, so a role swap with equal call counts would go unseen.
- **Bench requests have no role**; the arm stands in for it.
- **Requests with no request_id in the checkpoint** (4 bench rows: the 3 truncated ones of §2 and 1 R-1 invalid
  request) were joined to the latest unclaimed checkpoint dispatch up to 3 s before the wire dispatch; the joined key's next
  checkpoint event is the `failed` entry, which agrees.
- **No checkpoint**: R2-A-high-n6 (9 rows) and RP031 stage 2 bench folders (498 rows) were joined by position in
  `cells.jsonl` (stage 2 files are cumulative, so the tail of the file matching the wire count was used). None of these
  rows is truncated.
- **Rows outside the inventory**: 5 P3 rows belong to cells the inventory left out (an earlier attempt of
  `claude-tools|P023|33` and `claude-direct-mgl|P017|34`); they are in the TSV with `cell_key` "(not in inventory)".
  Earlier attempts, replays and aisong folders the inventory excludes were not read at all.
- **X38**: MG-375 has a worker key for 14 of its 15 truncated rows (1 row has none); MG-642's one truncated row has only a
  `target`. X38 MG-375/642 cells are outside the paired samples.
- **Song outcome for bench lines** is the cell status, not a song.

## 7. What this means for the paired design

1. Truncation is common only where the role limit is 400 tokens (13-32% of role calls on the frozen-ring aisong arms and the M lines, except R-4 C-low at 0.5%)
   and rare at 1,500 or 4,096. On those lines almost every kept song has at least one truncated role answer.
2. A truncated **plan** answer always fails the song (130 of 130); a truncated **role** answer never did (0 of 1,369),
   and its model contribution was discarded (item 56, corrected 2026-12-11: notes not replaced). A truncated **bench** request always ended a failed cell (6 of 6).
3. Failure labels hide truncation: `response.tool_input` (1,126 role runs; 3 bench cells) and `provider.max_tokens`
   (plan) are both truncation outcomes, and only `response.truncated` names it. Counting only ok=false rows (register
   item 10, RP-031 ruling) gives 225 of the 1,521.
4. The inventory's `max_tokens` column misses 3 rows (§2); fix it before any truncation stratum is reused.

Status: done for the inventory's cells. Open: the role assignment is inferred; earlier attempts and replays are not
covered.

The full join table (6.6 MB) and the join script are kept in out/claude-code-arm/tcrit/ (gitignored); their sha256 values are in SHA256SUMS-out.txt.
