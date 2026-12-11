# T-crit: cross-tab of `response.tool_input`-labelled records (Codex 11.7.77, item 3, part 3)

Written 2026-12-11 (EST) by a read-only research agent. Offline and doc-only: no provider call, no binary run, nothing
committed. Holdout paths were never opened, listed or hashed.

**Input.** `out/claude-code-arm/tcrit/truncation-join.tsv` (23,599 rows; see [truncation.md](truncation.md) §1 for the
join rules), plus each aisong cell's `result.json` in MidiGenesis-out for the per-role proposal counts
(`generation.tool_decisions`, lines "<role>: N tool call(s), M tool proposal(s)") and the cell's
`transport_attempts_delta`. The cross-tab script is kept in the session scratchpad (`xtab.py`), not in the repository.
Scope is the paired inventory's cells only (earlier attempts and replays it leaves out are not covered, as in
truncation.md §6).

## 1. Units

- **Role run** (aisong): one role in one cell, i.e. the consecutive role calls the join gives to that role. A role run
  is "tool_input-labelled" when `generation.tool_loop_failures` has at least one `<role>: response.tool_input` entry.
  **1,126 role runs**, 4,123 role requests.
- **Bench cell**: a bench cell whose cell error is `response.tool_input` (`cells.jsonl`). **3 cells**, 7 requests.
- Together: 4,130 join rows (request level).

## 2. Dimensions and where each comes from

| Dimension | Source | Values used | Recorded? |
|---|---|---|---|
| stop_reason | wire `result.stop_reason` per request | `tool_use`, `max_tokens`, `end_turn` | yes |
| completeness | per request: `max_tokens` = truncated call; `tool_use` = complete call; `end_turn` = no call. Per role run: "truncated call" if any of its requests stopped at `max_tokens` | | derived from stop_reason (the answer body is not in the wire log, so the cut tool-call JSON itself is not seen) |
| attempt | folder suffix `-aN` (join `attempt`) | 1, 2 | yes |
| retry | (a) further calls by the same role after its last truncated call (join `later_reqs_same_role`); (b) number of tool-loop failure entries for the role (a second entry = a second loop); (c) transport retries = `transport_attempts_delta` minus `wire_log_totals.dispatched` per cell | | (a), (b) yes; (c) per cell only, not per request |
| role | join `role` (inferred from `per_role_calls` and `role_order`, truncation.md §1) | 6 tool roles; bench has no role | inferred |
| proposal applied | per role: tool proposals from `tool_decisions`; per cell: `generation.proposals.final_status` | yes / no / unknown | **per-role tool proposals: yes. Which role a cell-level (non-tool) proposal came from: not recorded** |

## 3. Role runs (1,126)

**Completeness.** 1,126 of 1,126 contain a truncated call (`max_tokens`); 0 tool_input-labelled role runs have no
truncated call. Of the truncated calls, 1,108 runs' last truncated call was ok=true and 18 were ok=false
`response.truncated`. Role limit: 400 tokens in 1,120 runs, 1,500 in 4 (T2), 4,096 in 2 (P2).

**stop_reason of the truncated call × stop_reason of the role's last call**

| truncated call | role's last call | runs |
|---|---|---|
| max_tokens | max_tokens (role ended on it) | 758 |
| max_tokens | end_turn | 229 |
| max_tokens | tool_use | 139 |

**Attempt.** 1 = 1,074; 2 = 52 (all T2 `-a2` folders).

**Retry.**
- (a) Role ended on the truncated call: 758. Role made further call(s) after it: 368.
- (b) Failure entries per role run: 1 entry (`response.tool_input`) 956; 2 entries 170 (`response.tool_input;tool.loop_limit` 139,
  `response.tool_input;response.tool_input` 29, `response.tool_input;response.truncated` 2).
- (c) Transport retries: `transport_attempts_delta` equals `dispatched` in every cell holding these 1,126 runs (extra = 0).

**Role.** rhythmic_analyst 259, independent_critic 245, harmonic_analyst 222, mix_texture_reviewer 154,
transition_specialist 141, music_theorist 105.

**Proposal applied.** **No** for all 1,126 by the per-role record: every one of these roles reports "0 tool
proposal(s)". (Over all 3,516 role-loop lines in the joined aisong cells, 71 report at least one tool proposal; none of
them is tool_input-labelled.) Cell-level proposals (`generation.proposals`, nearly all applied) cannot be assigned to a
role, so whether a role's non-tool contribution reached an applied proposal is **unknown** from the records; register
item 56 (corrected 2026-12-11) says the role's model contribution was discarded and the role fell back to Offline.

**Song outcome.** All 1,126 runs are in kept songs.

**Full cross-tab: role's last stop_reason × completeness × attempt × retry (a) × role × proposal applied**

| last stop_reason | completeness | attempt | retry (a) | role | tool proposal applied | runs |
|---|---|---|---|---|---|---|
| max_tokens | truncated call | 1 | none, ended on truncated call | independent_critic | no (0 proposals) | 236 |
| max_tokens | truncated call | 1 | none | transition_specialist | no | 133 |
| max_tokens | truncated call | 1 | none | harmonic_analyst | no | 130 |
| end_turn | truncated call | 1 | further call(s) | rhythmic_analyst | no | 125 |
| max_tokens | truncated call | 1 | none | music_theorist | no | 98 |
| max_tokens | truncated call | 1 | none | rhythmic_analyst | no | 83 |
| end_turn | truncated call | 1 | further call(s) | mix_texture_reviewer | no | 55 |
| tool_use | truncated call | 1 | further call(s) | mix_texture_reviewer | no | 48 |
| end_turn | truncated call | 1 | further call(s) | harmonic_analyst | no | 44 |
| max_tokens | truncated call | 1 | none | mix_texture_reviewer | no | 42 |
| tool_use | truncated call | 1 | further call(s) | rhythmic_analyst | no | 41 |
| tool_use | truncated call | 1 | further call(s) | harmonic_analyst | no | 39 |
| max_tokens | truncated call | 2 | none | independent_critic | no | 9 |
| max_tokens | truncated call | 2 | none | transition_specialist | no | 8 |
| max_tokens | truncated call | 2 | none | music_theorist | no | 7 |
| tool_use | truncated call | 2 | further call(s) | harmonic_analyst | no | 5 |
| max_tokens | truncated call | 2 | none | harmonic_analyst | no | 4 |
| max_tokens | truncated call | 2 | none | mix_texture_reviewer | no | 4 |
| max_tokens | truncated call | 2 | none | rhythmic_analyst | no | 4 |
| end_turn | truncated call | 2 | further call(s) | rhythmic_analyst | no | 3 |
| tool_use | truncated call | 2 | further call(s) | mix_texture_reviewer | no | 3 |
| tool_use | truncated call | 2 | further call(s) | rhythmic_analyst | no | 3 |
| end_turn | truncated call | 2 | further call(s) | mix_texture_reviewer | no | 2 |
| **Total** | | | | | | **1,126** |

The "complete" level of completeness is empty, and the proposal level is "no" throughout, so the 6-way table reduces
to stop_reason × attempt × retry × role. Pattern: independent_critic, transition_specialist and music_theorist almost
always end on the truncated call (their last call is cut); rhythmic_analyst, mix_texture_reviewer and
harmonic_analyst often call again after it.

**By line × attempt.** RP031 165, M3 129, R-4 115, M4 113, M1c 90, RR-3 84, R-3 79, RR-5 77, M6b 70, M2 69, R-6 47,
M1 11, M0 8, M6a 6, P2 2 (all attempt 1); T2 9 at attempt 1 and 52 at attempt 2.

## 4. Request level (4,130 rows)

| phase | stop_reason | completeness of the call | attempt | rows |
|---|---|---|---|---|
| role | tool_use | complete | 1 | 2,550 |
| role | max_tokens | truncated | 1 | 1,135 |
| role | end_turn | no call | 1 | 224 |
| role | tool_use | complete | 2 | 149 |
| role | max_tokens | truncated | 2 | 60 |
| role | end_turn | no call | 2 | 5 |
| bench | tool_use | complete | 1 | 4 |
| bench | max_tokens | truncated | 1 | 3 |

ok / failure_code: `tool_use` 2,703 all ok=true; `max_tokens` 1,180 ok=true and 18 ok=false `response.truncated`;
`end_turn` 229 ok=true. So 1,198 truncated requests sit inside the 1,129 tool_input-labelled units (some runs have two).

## 5. Bench cells (3)

| Line | Cell | Requests | Last request | Output / limit | ok | Later requests | Cell |
|---|---|---|---|---|---|---|---|
| T1 | claude-tools P019 s2 | 2 (tool_use, max_tokens) | max_tokens | 8,192 / 8,192 | true | 0 | failed |
| T1b-L5 | claude-tools P023 s4 | 3 (tool_use, tool_use, max_tokens) | max_tokens | 8,192 / 8,192 | true | 0 | failed |
| T1b-ext-P42@6 | claude-tools P010 s42 | 2 (tool_use, max_tokens) | max_tokens | 8,192 / 8,192 | true | 0 | failed |

Attempt 1 in all three; no retry or repair after the truncated request (each ended its cell); role and proposal: not
applicable (bench has no roles and no proposals).

## 6. Dimensions not in the records

- **The cut tool-call text.** The wire log has no answer bodies, so "truncated call" means the request stopped at
  `max_tokens` inside a tool-loop role whose loop then failed `response.tool_input`. The JSON fragment itself is not
  inspected.
- **Which call a failure entry belongs to.** `tool_loop_failures` names the role and code, not the request, so for
  the 29 runs with two `response.tool_input` entries the pairing of entry to request is not recorded.
- **Per-role attribution of cell-level proposals.** Not recorded; only the per-role tool-proposal count is.
- **Per-request transport retries.** Only the per-cell `transport_attempts_delta` exists (0 extra in these cells).
- **Role on each send.** Inferred, not recorded (truncation.md §6).
