# B95 T1b analysis plan: bench tool-iteration limit 6 vs 12 (frozen build, exploratory, not evidence)

Prepared 2026-12-10 by a research doc-only agent, outcome-blind: no file under C:/GIT/MidiGenesis-out was opened.
Label for every table: "MIDI lane exploratory study T1b, engineering share; not evidence".

Sources (research/paper unless named):
- t1b-protocol.md sha256 d63e947c6dd370d4641f4b7af51435263329e42c8294d67155620a71cf1d4b41 (§1-§10, B1, B2);
- rulings-2026-12-10.md §70, §73, §74, §76, §77 (read by line range only);
- agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md Part 0 and Part 1 (earlier plan; its Part 0 defaults were put to
  research in rulings §34, which this agent did not read; items marked **[b4 default, confirm §34]** must be checked
  against §34 before use);
- agents-1210b/b81-mg1141-1142-acceptance.md §2.7 (truncation counts after the fact);
- code at 3190b5597: tests/tools/real_validation.cpp (cmdBench :2210-2450), src/evolution/comparative_benchmark.cpp
  (reportToJson :766-855).

Disclosure: b4 quotes the L1 aggregate of rulings §27 (seen by research before that plan). This agent saw it there.
Nothing below was chosen because of it. §27 itself was not read.

## 1. Lines and cells

| Line | Effort | Seed | Iter | Arm | Cells expected | Out folder | Wrapper |
|---|---|---|---|---|---|---|---|
| L1 | medium | 4 | 6 | claude-tools | 30 | `<T1b>/L1` | mw5.2 fa944a6c |
| L2 | medium | 4 | 12 | claude-tools | 30, in 3 segments | `<T1b>/L2` (one folder for all segments) | mw5.3 c14bdabc (§76) |
| L3 | medium | 5 | 12 | claude-tools | 30 | `<T1b>/L3` | as run (lead names it) |
| L4 | medium | 5 | 6 | claude-tools | 30 | `<T1b>/L4` | as run |
| L5 | high | 4 | 6 | claude-tools | 30 | `<T1b>/L5` | as run |
| L6 | high | 4 | 12 | claude-tools | 30 | `<T1b>/L6` | as run |

Prompts: P001-P030 (docs/lab/engineering/protocol/prompts/tuning.json, 30 ids). Cell key in cells.jsonl is
`arm|prompt|seed` (real_validation.cpp:2357, :2372). Effort and iteration limit are not in the row; they come from the
line folder and its result.json `budget.effort` / `budget.tool_iterations` (:2433-2438).

## 2. Input files and fields

Per line, from the final line folder only:

| File | Use | Fields read |
|---|---|---|
| `<T1b>/L<n>/cells.jsonl` | the analysis table, one row per cell | see below |
| `<T1b>/L<n>/result.json` (L2: `T1b-L2-seg<k>-a<n>-result.json`, one per process, §76) | identity only | `budget.effort`, `budget.tool_iterations`, `budget.repairs`, `seeds`, `prompts`, `arms`, `cells_run_this_process` |
| `<T1b>/L<n>/wire.jsonl` (append-only, §76) | truncated sends (§70, b81 §2.7 item 1) | `event`, `id`, `stop_reason`, `failure_code` |
| share spend file through spendTotal reads (S before/after each line or segment, logged by t1brun.sh / t1bseg.sh) | billed USD (§76) | before, after |
| T1b-run.log, t1b-state.txt, `T1b-GO-L<n>` / `T1b-GO-L2-seg<k>` | process facts | times, rc, W, C, S, shas, pauses, hand start (§73) |

cells.jsonl row fields (comparative_benchmark.cpp:820-852), classed:

| Class | Fields |
|---|---|
| Key | `arm`, `prompt`, `seed` |
| Process (read) | `requests`, `repairs`, `tool_calls`, `usd`, `input_tokens`, `output_tokens`, `cache_*_tokens`, `usage_complete`, `stop_reasons`, `model`, `real`, `mock`, `millis` |
| Outcome (read only in the analysis step, after the structure check) | `status`, `error` (failure code) |
| Outcome (never read) | `accepted` (refinement count, protocol §5), `outcomes`, `fitness_*`, `evaluations`, `proposals`, `midi_sha256`, `mgl_sha256`, `note` |

Code facts that shape the structure (3190b5597):
- A cell refused before any request (cap, halted run, chain budget refusal, billing refusal) is **not appended**; the
  run stops (:2380-2384). A resume skips every key already in cells.jsonl (:2347-2369). So the final file holds at
  most one row per key, and a key-switch rerun appears as one row. Duplicate keys are a structure failure.
- `usd` in a row is that cell's tokens times the price table (:2385-2388). It is a cross-check, not the bill.

## 3. Registered estimand and method (protocol §5-§6, as stated)

- Pair = (prompt, seed, effort) with a cell in both the @6 and @12 line: medium L1/L2 (seed 4) and L4/L3 (seed 5),
  60 pairs; high L5/L6 (seed 4), 30 pairs.
- Accepted = `status == "ok"`. The integer `accepted` field is not used.
- Primary (medium): paired difference in acceptance, @12 minus @6, over complete medium pairs, 90% two-sided paired
  Newcombe hybrid score interval, method 10. Method 10 is read as settled for protocol O in O7 and in the corrected
  t1-report.md: Wilson limits without continuity correction, combined through a phi whose numerator is
  max(eh - fg - n/2, 0) when eh > fg (eh - fg otherwise; phi 0 when a margin product is 0), as O7 words it; method 8 (plain phi) as a sensitivity row; golden (20,12,2,16) at 95%: method 10 0.056156 to
  0.329207, method 8 0.061805 to 0.324162. z = 1.644854 for 90%.
- High replicate: same estimand over 30 high pairs, beside the primary, not a decision rule.
- Secondary: `tool.loop_limit` cells per line; requests, repairs, tool calls per cell; USD per accepted cell per limit
  (billed USD of the limit's lines / its accepted cells); failure codes of failed cells, by count.
- Decision rules (a)-(c) and verdict words exactly as protocol §6, including the 9 rule. Rule (a) with fewer than 60
  @12 cells: 5% of those run, rounded down **[b4 default T1b-1, confirm §34]**. Rule (c) over all run cells of the
  medium lines, complete-pairs row beside **[b4 default T1b-2, confirm §34]**.

## 4. Segment and pooling rules for L2 (§74, §76, §77, §73)

- L2 runs the same 30 cells, briefs, seed, settings and order in consecutive segments of about 10 (boundaries fixed
  before the first send and logged with the run script's sha). Each segment has its own dry run, W, C and refusal
  tests; segments 2 and 3 each need a share check against 185.16 (§76).
- **The pooled L2 analysis reads `<T1b>/L2/cells.jsonl`, which must end with 30 distinct cells** (§76). L2 is one line;
  the split is a process fact in the report, not a stratum. No per-segment estimate is reported.
- Per-process result.json files are kept as `T1b-L2-seg<k>-a<n>-result.json`; they are identity records only, never
  summed (result.json is per process).
- Billing for L2 = sum over segments of (S after - S before) from the share spend file. wire.jsonl is append-only, so
  truncated-send counts read the final `<T1b>/L2/wire.jsonl` once, deduplicated by `id`.
- A refused segment stops the line: later segments are "not run (budget)", recorded per cell, never skipped silently
  (§74). A run-lock "blocked" dry run is operational: no not-run mark, no STOPPED, retry when free (§77). It is never
  a not_run.
- A cell over 6.00 USD pauses before the next segment until `T1b-GO-L2-seg<k>`; cells already running finish; the pause
  is recorded (§76 b). The 1.00 USD watcher logs only (B2).
- L2's hand start at about 12:39 (`sh t1brun.sh 0 2`, unchanged script) is a process fact, not a deviation (§73).

## 5. Truncated-role count columns (§70, b81 §2.7)

Bench cells have no Coordinator role path. Whether any offline fallback can occur inside a bench cell is a lead fact
still to confirm (b81 §2.7 table). Columns per line:

| Column | Source | Meaning |
|---|---|---|
| `trunc_sends_upper` | final `wire.jsonl`: distinct `id` of `event == "result"` with `stop_reason` in {max_tokens, length} or `failure_code == "response.truncated"` | upper bound on truncated answers; never from result.json `wire.results[]` of a resumed line |
| `trunc_roles_lower` | not available for bench (no `generation.tool_loop_failures`) | write "n/a (bench)", never 0 |
| `stop_reasons_max_tokens` | cells.jsonl `stop_reasons` entries equal to max_tokens/length | cross-check only |

Report wording (§70.3): "includes offline fallback parts where roles were truncated" if the lead confirms a fallback
path for bench; otherwise "truncated sends counted; no role fallback path in bench (lead fact <ref>)".

## 6. Missing data and not-run handling

| Event | Class | Effect on pairs |
|---|---|---|
| status ok | accepted | in |
| model-answered failure (`tool.loop_limit`, invalid plan, `response.truncated`, `response.tool_input`, content refusal) | not accepted (outcome) | in |
| billing or credit refusal before any token, then key switch and rerun | the rerun row is the cell (cells.jsonl holds one row) | in |
| provider refusal before any answer, not rerun | pair excluded, listed; sensitivity counts it as not accepted (protocol §7) | out of primary |
| budget/cap refusal inside a cell **[b4 default G4, confirm §34]** | pair excluded; sensitivity not accepted | out of primary |
| segment refused (budget) or line cut by cap/22:30 | "not run (budget)" / "not run (cap)" / "not run (time)" per cell | missing; complete pairs analysed, cut reported with pairs per effort |
| run-lock block (§77) | operational, retry | never missing, never not_run |
| rc other than 0 not pre-ruled | stops the study (protocol §7) | later lines not run |

## 7. Pre-analysis structure check

`python -I check_t1b.py --line L<n> <T1b>/L<n>/cells.jsonl [--notrun <file>]`, run on every line before any outcome
field is tabulated. It prints no status counts. Pass needed for: 30 distinct keys (or 30 = rows + not-run records),
arm claude-tools only, the line's seed only, prompts in P001-P030, required fields present with the right types,
`real` true and `mock` false, no `-copy` path.

## 8. Result-table template (blank)

T1b-T1. Medium 2x2, complete pairs

| | @12 ok | @12 not ok | Total |
|---|---|---|---|
| @6 ok | | | |
| @6 not ok | | | |
| Total | | | |

@12 - @6: ___; 90% interval method 10: ( ___ , ___ ); method 8: ( ___ , ___ ); pairs ___; excluded ___.
Same shell: T1b-T2 high (30 pairs), T1b-T3 sensitivity (excluded cells as not accepted).

T1b-T4. Per line (process fields and counts)

| Line | Eff | Seed | Iter | Segments | Cells | ok | loop_limit | other not ok | excluded | not run (reason) | Requests | Repairs | Tool calls | Billed USD | Row-usd sum | trunc_sends_upper | trunc_roles_lower |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| L1 | med | 4 | 6 | 1 | | | | | | | | | | | | | n/a (bench) |
| L2 | med | 4 | 12 | 3 | | | | | | | | | | | | | n/a (bench) |
| L3 | med | 5 | 12 | | | | | | | | | | | | | | n/a (bench) |
| L4 | med | 5 | 6 | | | | | | | | | | | | | | n/a (bench) |
| L5 | high | 4 | 6 | | | | | | | | | | | | | | n/a (bench) |
| L6 | high | 4 | 12 | | | | | | | | | | | | | | n/a (bench) |

T1b-T5. L2 segments (process only)

| Seg | Cells (boundary) | Start EST | End EST | S before | Dry-run W | C | Room check vs 185.16 | Billed | Pause/GO | Lock blocks (operational) | Result file |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | | | | | | | n/a | | | | T1b-L2-seg1-a_-result.json |
| 2 | | | | | | | | | | | |
| 3 | | | | | | | | | | | |

T1b-T6. Decision rules (medium)

| Rule | Threshold | Value | Holds? |
|---|---|---|---|
| (a) loop_limit @12 | <= 3 of 60 (5% of run, rounded down, if fewer) | | |
| (b) estimate; 90% lower bound | >= 0; > -0.05 | | |
| (c) billed USD per accepted, 12 / 6 | <= 1.25 | | |
| Verdict (§6 words) | | | |
| High replicate estimate < 0? | | | |

T1b-T7. Failure codes by limit and effort (code x {@6, @12} x {medium, high}), counts.

Process facts to list: wrapper and driver shas per line (mw5.2 fa944a6c; mw5.3 c14bdabc; t1bseg.sh fc929de1 and its
§77 replacement sha; t1bseg-test 474d459a), binary re-hash 46/46 per line, ks.sh 68489d6e (§75), the §73 hand start,
segment boundaries, key switches, 6.00 pauses, lock blocks, study spend vs 120.00.
