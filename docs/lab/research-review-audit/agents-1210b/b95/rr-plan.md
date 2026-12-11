# B95 RR analysis plan: post-RC1 replication supplement (exploratory)

Prepared 2026-12-10 by a research doc-only agent, outcome-blind: no file under C:/GIT/MidiGenesis-out was opened and no
RR result exists in any source read. Label: "post-RC1 replication supplement, exploratory; not an RC1 entry, not pooled
into any registered analysis".

Sources: rr-replication-protocol.md sha256 262284573a3d2e335c743b432a34d7d57c9c02065fd7f619473846d16c4972bd (§1-§7,
C1, C2); rulings-2026-12-10.md §47, §52, §58, §62, §70, §73, §75, §77 (by line range); t1-report.md (header and primary
table, already public; it is the result RR-1 replicates); b4 Part 0 and Part 3 (defaults marked **[b4 default, confirm
§34]**; §34 was not read by this agent); b81 §2.7; code at 3190b5597 (real_validation.cpp cmdBench, cmdAiSong).

## 1. Lines

| Line | Command core | Arms | Seeds | Expected rows | Folder (final) |
|---|---|---|---|---|---|
| RR-1a | bench, `--seeds 31` (§52) | claude-direct-mgl, claude-tools | 31 | 60 (30 x 2) | `<RR>/RR-1a` |
| RR-1b | bench, `--seeds 32` (§52) | claude-direct-mgl, claude-tools | 32 | 60 | `<RR>/RR-1b` |
| RR-2 | bench `--tool-iterations 2` | claude-tools | 31, 32 (C2) | 60 | `<RR>/RR-2` |
| RR-3 | aisong `--seed 1`, one process per brief | (arm C) | 1 | 30 result.json | `<RR>/RR-3/<brief>` |
| RR-4 | bench `--repairs 0` | claude-direct-mgl | 21-30 | 300 | `<RR>/RR-4` |
| RR-5 | as RR-3 | (arm C) | 1 | 30 result.json | `<RR>/RR-5/<brief>` |

Folder names are as written by rr.sh 508048a9; the lead confirms them before the read. Order: RR-1a, RR-1b (needs
RR-1a `.clean`), RR-2 (needs RR-1b `.clean`), then RR-3..RR-5; bare RR-1 is refused by the driver (§58).
`RR/RR-1a-attempt1-1240/` is the stopped-before-send attempt (§75): it is a process record, never a cell source.

## 2. Input files and fields

| File | Use | Fields |
|---|---|---|
| `<final folder>/cells.jsonl` (bench lines) | analysis rows | key: `arm`, `prompt`, `seed`; process: `requests`, `repairs`, `tool_calls`, tokens, `usd`, `stop_reasons`, `model`, `real`, `mock`; outcome: `status`, `error` |
| `<final folder>/result.json` | identity per process only | `budget.*`, `seeds`, `arms`, `prompts`, `cells_run_this_process` |
| `<final folder>/wire.jsonl` | truncated sends (b81 §2.7 item 1) | `event`, `id`, `stop_reason`, `failure_code` |
| RR-3/RR-5 `<brief>/result.json` | arm C samples | process: `plan.status`, `plan.real_path`, `generation.tool_loop_failures`, `wire.charged_usd_this_run`; outcome: everything under `final` |
| research share spend-total reads (S before/after per line, logged by rr.sh) | billed USD | before, after |
| RR-run.log, operator.log, `.clean` markers | process facts | W, C, S0, shas, key switches, segments |

**Folders (§62).** One cell = the final folder. On a key refusal rr.sh copies attempt 1 to `<folder>-seg<N>-copy` and
resumes in `<folder>` from its checkpoint; nothing is resent. `-segN-copy` folders are segments, not attempts or
samples. **Billing and every count come from the final folder only; never add `-segN-copy` folders** (their wire logs
and cells are copies of what the final folder already holds). G2 (duplicates and attempts) is taken over the whole
resumed record in the final folder.

## 3. Registered estimand and method (protocol §4, C2, §52)

- **RR-1.** Pair = (prompt, seed) over seeds 31 and 32 = RR-1a pairs plus RR-1b pairs, 60 pairs. The split by seed
  changes only the run order (§52): cells, pairs, estimand and analysis are those registered. RR-1a and RR-1b are
  pooled into one RR-1 2x2; the split is a process fact. Accepted = `status == "ok"`; difference = tools minus direct;
  90% paired Newcombe interval, method 10 (continuity-corrected phi as in O7 and the corrected t1-report.md; method 8
  beside it as sensitivity).
- **Replication criterion:** 90% lower bound > 0 gives "T1 replicated", otherwise "not replicated". It is the only
  verdict; T1's other reports (loop_limit count, cost per accepted plan, failure codes) are descriptive **[b4 default
  RR-b, confirm §34]**.
- Reported beside T1: +0.317, method 10 (0.203, 0.423), method 8 (0.207, 0.420) (t1-report.md correction).
- Pooled T1 + RR-1 (seeds 2, 3, 31, 32; 120 pairs): descriptive only, one 2x2 with a method-10 interval and no verdict
  **[b4 default RR-a, confirm §34]**.
- The direct cells of RR-1 count as A samples 6-7 (sample numbers, not labels, C2).
- **Arm samples (RR-2..RR-5, plus RR-1 direct):** each new plan realised offline at engine seeds 1-5 by the registered
  offline route after the paid lane, at 0 USD; registered variance statistic (per-brief range and SD, medians over
  briefs) with and without RR samples; RC1's arm contrasts recomputed descriptively. No tests, no p values, nothing in
  the Holm family. This part waits for RC1's registered analysis (T6) and never replaces RC1 rows.
- Sample map **[b4 default RR-d, confirm §34]**: A 6-7 = RR-1 direct seeds 31, 32; B 6-7 = RR-2 seeds 31, 32; C 4 =
  RR-3; C 5 = RR-5; D draw 3 = RR-4 seeds 21-30.

## 4. Cap, cut and segment rules

- Per line C = S + min(W, 150.00 - supplement spend so far) (protocol §3, §52). RR-1a attempt 2: S0 219.371478, W
  202.61, C 369.371478, logged before the send (§75).
- A cap stop inside RR-1b ends the supplement; pairs completed before it count (§52). Then RR-1 is analysed over
  complete pairs and the criterion is applied with n stated **[b4 default RR-c, confirm §34]**. If RR-1a is cut,
  RR-1b does not run (no `.clean`), and RR-1 is reported over RR-1a's complete pairs with the cut.
- A run-lock block is operational: no not-run mark, retry when free (the §77 principle). It never makes a cell missing.

## 5. Truncated-role count columns (§70, b81 §2.7)

| Line | `trunc_sends_upper` | `trunc_roles_lower` |
|---|---|---|
| RR-1a, RR-1b, RR-2, RR-4 (bench) | final `wire.jsonl`, distinct `id` of `result` events with `stop_reason` in {max_tokens, length} or `failure_code == "response.truncated"` | "n/a (bench)"; whether bench has a fallback path is a lead fact (b81) |
| RR-3, RR-5 (aisong) | same, final folder `wire.jsonl` only, never `-segN-copy` | count of `generation.tool_loop_failures` entries ending `: response.truncated` or `: tool.truncated` (includes context-window cases) |

Never use result.json `wire.results[]` for a resumed folder (last process only). Wording: "includes offline fallback
parts where roles were truncated" for the aisong lines.

## 6. Missing data and not-run handling

| Event | Class |
|---|---|
| status ok | accepted |
| model-answered failure | not accepted (outcome) |
| billing/credit refusal before any token, key switch, resume in the same folder | the final row is the cell (no row is written for the refused try, real_validation.cpp:2380-2384) |
| provider refusal before any answer, not rerun | pair excluded and listed; sensitivity: not accepted |
| line cut by cap / 22:30 | cells "not run (cap)" / "not run (time)", listed; later lines not run |
| run-lock block | operational, never not_run |
| arm C plan refused or failed | 0 under ITT (arm analysis) |
| RR-1a attempt 1 (stopped before send, §75) | process fact, no spend, not a cell |

## 7. Pre-analysis structure check

`python -I check_rr.py --line RR-1a|RR-1b|RR-2|RR-4 <final>/cells.jsonl [--notrun <file>]`. It refuses any path
containing `-seg` with `-copy` or `attempt1`, checks distinct keys, arms, seeds and prompts per line, counts (60, 60,
60, 300), required field types, `real` true and `mock` false, and prints no status counts. RR-1 pooled: run it on
RR-1a and RR-1b, then `--pair-check RR-1a.jsonl RR-1b.jsonl` confirms 60 distinct (prompt, seed) pairs across the two
with both arms each.

## 8. Result-table template (blank)

RR-T1. RR-1 2x2, pooled RR-1a + RR-1b, complete pairs

| | Tools ok | Tools not ok | Total |
|---|---|---|---|
| Direct ok | | | |
| Direct not ok | | | |
| Total | | | |

Tools - direct: ___; 90% method 10 ( ___ , ___ ); method 8 ( ___ , ___ ); pairs ___ (seed 31 ___, seed 32 ___);
excluded ___; verdict: ___.

RR-T2. Beside T1

| | Pairs | Tools ok | Direct ok | Difference | 90% method 10 | 90% method 8 | Note |
|---|---|---|---|---|---|---|---|
| T1 (seeds 2, 3) | 60 | 54 | 35 | +0.317 | (0.203, 0.423) | (0.207, 0.420) | t1-report.md, corrected |
| RR-1 (seeds 31, 32) | | | | | | | verdict row |
| Pooled T1 + RR-1 | | | | | | | descriptive, no verdict |

RR-T3. Per line (process; final folder only)

| Line | Rows | Distinct keys | Not run (reason) | Segments (-segN-copy count) | S before | W | C | Billed USD | Row-usd sum | Requests | Repairs | Tool calls | trunc_sends_upper | trunc_roles_lower |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RR-1a | | | | | 219.371478 | 202.61 | 369.371478 | | | | | | | n/a (bench) |
| RR-1b | | | | | | | | | | | | | | n/a (bench) |
| RR-2 | | | | | | | | | | | | | | n/a (bench) |
| RR-3 | | | | | | | | | | | | | | |
| RR-4 | | | | | | | | | | | | | | n/a (bench) |
| RR-5 | | | | | | | | | | | | | | |
| Supplement total vs 150.00 | | | | | | | | | | | | | | |

RR-T4. RR-1 per arm: cells, ok, loop_limit, failure codes, billed USD (attributed by row-usd share), USD per ok.

RR-T5. Arm samples: arm, sample no., line, plans usable, ITT 0, route failures, missing.

RR-T6. Variance statistic per arm: RC1 only vs RC1 + RR (median per-brief range, median per-brief SD).

RR-T7. RC1 arm contrasts recomputed with all samples, descriptive, beside RC1's own.

Process facts to list: rr.sh 508048a9 and rvr.sh 6e8930ac (§58), ks.sh 3893f7aa -> 68489d6e and laneproc planted
check 1006f8ac 5/5 (§73, §75), the attempt-1 `s0()` stdout defect and its folder (§75), deviation item 47 and the next
item's one line, binary re-hash 46/46 per line, key switches and segments, 6.00 pauses, lines of other lanes between
RR lines.
