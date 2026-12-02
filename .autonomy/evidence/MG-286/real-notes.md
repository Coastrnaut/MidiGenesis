# MG-286 real-model arms of the comparative benchmark: evidence notes

## Owner decision (given in chat on 2026-12-01)

MG-286: "Build + Qwen + Claude" - implement the real-model arms of `comparative_benchmark` (until then fixed "blocked"
placeholder entries) and run them on local Qwen and on Claude within the same hard total Claude spend cap as MG-375
("Qwen + raise cap"): 30 USD, including the 1.446825 USD spent earlier that day.

## What was built (commits 74f1fd52, 15ddf6f1, 35264900, afdc915b on this branch)

- Core (`src/evolution/comparative_benchmark.cpp`, Qt-free, network-free; the provider is injected):
  `bench::generateRealArm` runs one real-model cell under one matched budget for every arm and provider: the same
  system prompt (`realArmSystemPrompt()`: an instruction plus the MG-163 MGL reference, 6,466 characters, sha256
  `result.json.budget.system_prompt_sha256`), the same user text (prompt text and hints), max_tokens 8192, up to 2 repair
  turns after an unparsable or uncompilable plan (the MGL diagnostics are sent back), and the cell's seed for the MGL
  compiler. Arms: `local-llm` and `claude-direct-mgl` (direct MGL), `local-llm-tools` and `claude-tools` (the same
  procedure with two read-only MGL tools in an MG-174 strict tool loop, up to 6 provider calls per attempt:
  `mgl_check` = parse and compile with the cell seed, diagnostics or a track/bar summary, no metric values;
  `mgl_engines` = the engine catalog for a role). `A4` = the claude-direct-mgl plan of the same prompt and seed followed
  by the A1 critique refinement with the shared budget of 24 proposals (no further request). Scripted mocks are refused
  unless a test allows them and are never counted. Real cells carry requests, repairs, tool calls, tokens, stop
  reasons, the accepted plan's hash and the USD from the official price; comparisons pair them with the offline arms
  and with each other (exploratory, outside the preregistered Holm family; A4 vs A1 is the preregistered cell and
  enters the family when A4 cells exist).
- `compare_tool merge-real`: adds the real cells to the committed offline tuning report
  (`docs/benchmarks/round2-comparative-tuning.json`, unchanged; its check still passes) and recomputes every comparison.
- `real_validation bench` (developer tool, never run by CTest): runs the real arms against one provider through the
  MG-482 factory chain and the spend wire guard, saves every answer to a checkpoint (replay on restart; a request with an
  unknown outcome is never resent), records each finished cell durably (`cells.jsonl`) and writes each accepted plan to
  `mgl/<arm>_<prompt>_<seed>.mgl`.
- Tests: `test_comparative_real_arms` (scripted mocks only: refusal of mocks by default, direct plan accepted, repair turn
  carries diagnostics, invalid plan after repairs fails, provider failure stops the cell without resending, tool arm
  uses the read-only tools, identical system prompt / user text / max_tokens across all four arms, A4 and report
  round trip, mock cells never enter comparisons or cost, real cells enter the exploratory comparisons and not the
  Holm family). `test_comparative_benchmark`, `benchmark.comparative_report` and `benchmark.comparative_reduced` pass
  unchanged.

## Runs (evidence directories)

- `real-claude-20261201T2103Z/` - `claude-opus-5-5`, official API, effort low, no streaming, first key-file account.
- `real-qwen-ctx66048-20261202T0220Z/` - `qwen/qwen3.8-27b` (Q4_K_M) in LM Studio on 127.0.0.1:1234, one request at a
  time, `loaded_context_length` 66048 (the owner reloaded the model on 2026-12-02 from 8192 tokens; every MG-286 Qwen
  cell ran at 66048).
- `real-comparative-report-20261202.json` - the merged report (360 offline cells + 282 real cells), `real-run-meta.json`
  its run metadata.

Each run directory: `cells.jsonl`, `wire.jsonl` (every request, no content), `result.json` (the last process's summary
plus `wire_log_totals` over all processes), `console.log`, `mgl/`.

## Coverage (what was cut, and why)

- Planned fixture: 30 tuning prompts x seeds 2026, 7, 99.
- Claude (cut by the 30 USD cap after MG-375 took 14.768592 USD): seed 2026 for all 30 prompts (both arms + A4), seed 7
  for P001-P025 (both arms + A4) and P026 (claude-direct-mgl + A4 only). The chain's in-memory budget layer refused the
  next request (P026 seed 7 claude-tools) before sending; the 9 never-sent cells it produced were removed from
  `cells.jsonl` (they had 0 requests) and the tool now stops on such a refusal (35264900). Seed 99 not run.
- Qwen (cut by time: about 215 s per cell, 180 cells would take about 10.7 h): a first prompt-major pass did P001-P004
  with all three seeds; at 13:07Z the run was switched at a cell boundary to the Claude-matched order: seed 2026 for all
  30 prompts, then seed 7 for P001-P025. The local-llm-tools request of P005 seed 2026 was in flight at the switch; it
  was never resent and that cell (`real.uncertain`) is left out of the report.
- Comparisons use only (prompt, seed) pairs present in both arms.

## Measured results (per arm)

| Arm | Cells ok / failed | Requests | Repairs | Tool calls | Input / output / reasoning tokens | Cost USD |
|---|---|---|---|---|---|---|
| claude-direct-mgl | 54 / 2 | 156 | 100 | 0 | 741,941 / 158,382 / - | 6.135404 |
| claude-tools | 55 / 0 | 178 | 41 | 86 | 1,039,922 / 136,063 / - | 6.880948 |
| A4 (from claude-direct-mgl) | 54 / 0 | 0 | 0 | 0 | 0 | 0 |
| local-llm | 46 / 13 | 141 | 82 | 0 | 343,511 / 925,390 / 884,999 | 0 |
| local-llm-tools | 28 / 30 | 257 | 0 | 486 | 2,729,986 / 567,695 / 473,847 | 0 |

- Claude: 334 requests, all HTTP 200 (252 end_turn, 82 tool_use), provider time 2,266 s; the two failed direct cells
  had no compilable plan after the repairs (an engine range error, an overlapping patch note).
- Qwen: 398 requests, all HTTP 200 (103 stop, 211 tool_calls, 84 length), provider time 23,306 s (6.5 h). Failed
  cells: local-llm 13 (no plan text or no compilable plan after the repairs); local-llm-tools 30 = 18 answers cut off at
  max_tokens inside the tool loop and 12 tool loops that reached the 6-call limit; the arm ends a cell on a tool-loop
  outcome without a repair turn (same rule for Claude, where it did not occur).
- Outcome comparisons (Wilcoxon, rank-biserial r with bootstrap interval, every pair listed) are in
  `real-comparative-report-20261202.json`; O1 and O2 are unknown for the offline arms (no chord map / resolution input),
  so the real-vs-A1 comparisons run on O3-O5 only. Example, measured: claude-direct-mgl vs A1 on O3 (energy arc fit):
  52 pairs, mean difference +0.1157, r +0.559. A4 vs A1 (the preregistered cell) runs on the Claude subset and enters
  the Holm family; it is exploratory development data on the tuning set, not the confirmatory holdout analysis.
- No quality claim: the outcomes are registered conformance metrics of single samples from non-deterministic models.

## What reached each endpoint (complete list)

- api.anthropic.com `POST /v1/messages` (`claude-opus-5-5`): 334 requests (17 of them in the 3-prompt calibration that is
  part of this set), all HTTP 200; request ids in `real-claude-20261201T2103Z/wire.jsonl` and
  `../real-runs-20261201/spend.jsonl`.
- 127.0.0.1:1234 `POST /v1/chat/completions` (`qwen/qwen3.8-27b`): 398 requests in this run; before it, two one-cell
  plumbing smokes at the 8192-token context (scratch directories, not kept): 3 requests that all stopped at the length
  limit with no answer text (they showed that the first system prompt with the full engine catalog, about 5,700 input
  tokens, left too little room; the catalog was removed from the shared prompt in 15ddf6f1 before any kept cell ran),
  then 2 requests with one accepted plan.

## Cost (Claude)

Price re-read 2026-12-01 at https://platform.claude.com/docs/en/about-claude/pricing (Opus 5.5: input 4, 5-minute cache
write 5, cache read 0.20, output 20 USD per million tokens). Worst case checked before every request against the durable
spend file under a cross-process lock; cumulative caps 2.5 USD (calibration) and 29.4 USD (the rest). MG-286 Claude:
**13.016352 USD**. Cumulative Claude spend 2026-12-01: 29.231769 of 30 USD (`../real-runs-20261201/spend.md`).

## Limitations

- Matched subsets, not the full 90-cell fixture; one sample per cell; Claude at effort low; Qwen with reasoning on.
- The tool arms offer only two MGL tools; the benchmark's arms differ only in the provider and tool access.
- Wall times are from one machine under load (other builds ran in parallel) and are indicative only.
