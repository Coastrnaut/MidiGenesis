# MG-375 real plan-only vs tool-use comparison: evidence notes

Tool: `real_validation fullsong` (tests/tools/real_validation.cpp, developer tool, never run by CTest), Release build
on this branch; the workflow is `orch::runFullSongWorkflow` with the new optional `providerWindows` selection
(commit 8220d918). Each run uses a fresh SQLite project (scratch directory, not committed).

Evidence:

- `real-qwen-20261201T1630Z/{plan_only,tool_use}/` - local `qwen/qwen3.8-27b` (LM Studio, http://127.0.0.1:1234).
- `real-claude-20261201T1630Z/{plan_only,tool_use,plan_only-rep2,tool_use-rep2}/` - `claude-opus-5-5`, two repetitions.
- `offline-reference-20261201/result.json` - the offline variant (native engine only, no provider) for reference.
- `real-comparison-20261201.json` - tool_use minus plan_only per pair: calls, tool calls, repair turns, tokens, windows
  not ingested, wall time, cost and every metric delta.
- In each run directory: `result.json` (the workflow report plus the wire summary) and `wire.jsonl` (every request:
  request id, usage, stop reason, timing; no content).

## Owner approval (given in chat on 2026-12-01)

"Qwen + capped Claude": Qwen for the full comparison; Claude only for a reduced comparison that fits the remaining
part of the hard 10 USD total Claude cap. Report measured numbers only.

## What was compared (scope actually run)

The five-minute, seven-track, 160-bar study (sections 16/32/32/16/48/16, 140 windows of 8 bars). **Reduced scope for
both providers**: only the first window of every track (bars 1-8, 7 windows: piano, lead, bass, drums, strings, pad,
arpeggio) went to the provider; the other 133 windows were composed by the native engine exactly as in the offline
variant. One worker (LM Studio returned HTTP 400 "speculative batch index ... not inside the current sub-batch" for two
parallel requests during a probe, so all runs send one request at a time), up to 2 repair re-asks per window, one
critique review round (no provider), same seed.

- plan_only: one provider request per window attempt, no tools.
- tool_use: the same request in an MG-174 tool loop offering the three read-only MG-374 evaluation tools (the workflow's
  curated set for this stage; strict, read/analyze only, no propose tool; at most 8 provider calls per loop).
- The harness adds the same system prompt to every window request in both variants (role, study context, the window's
  tick range, the published `mg.role.result/1` schema and a one-note example; 1951-1954 characters), because the
  workflow's window request alone does not describe the answer format.
- Qwen: max_tokens 8192 (reasoning model; reasoning counts against it), timeout 900 s. Claude: max_tokens 4096,
  `output_config.effort` low, no streaming.

**Why not the full 140-window comparison on Qwen**: measured Qwen time per window request was 36-110 s (mean of the 9
plan-only requests 84 s) with 1298-7340 reasoning tokens; at one request at a time the full study would need about
140 x 1.3 requests x 84 s = about 4.2 h per variant (more for tool use), and the LM Studio server failed parallel
requests. The 7-window comparison is what was run; the full run stays open (command below).

## Measured results (7 provider windows per run)

| Run | Calls | Tool calls | Repair turns | Windows not ingested | Input / output / reasoning tokens | Provider wall time | Cost USD |
|---|---|---|---|---|---|---|---|
| Qwen plan_only | 9 | 0 | 2 | 1 (truncated, no answer) | 5517 / 54329 / 38675 | 767.9 s | 0 (local) |
| Qwen tool_use | 15 | 13 | 0 | 2 | 18592 / 42882 / 37439 | 620.6 s | 0 (local) |
| Claude plan_only rep 1 | 10 | 0 | 3 | 1 (quarantined) | 9109 / 12130 / - | 94.4 s | 0.279036 |
| Claude tool_use rep 1 | 10 | 0 | 3 | 1 (stop max_tokens) | 15463 / 16016 / - | 131.3 s | 0.382172 |
| Claude plan_only rep 2 | 9 | 0 | 2 | 0 | 8183 / 11449 / - | 89.6 s | 0.261712 |
| Claude tool_use rep 2 | 11 | 0 | 4 | 1 (stop max_tokens) | 17071 / 17300 / - | 140.7 s | 0.414284 |

(Wall time is the whole workflow run including the native windows and the review round; the provider share is in
`wire.wall_ms_sum`. "Windows not ingested" = failed + quarantined jobs; a failed job is one whose provider answer was
missing or cut off, a quarantined one stayed invalid after the repairs.)

Observations (measured, no quality claim):

- Claude Opus 5.5 (effort low) made **0 tool calls** in both tool_use repetitions although the three evaluation tools
  were offered; the tool definitions added about 630 input tokens per request (mean input 1540-1580 vs 900-926). In
  both repetitions one tool_use window stopped at max_tokens 4096 and was not ingested (the tool loop does not re-ask
  after a cut-off answer; plan_only re-asks after an unparsable answer).
- Qwen made 13 tool calls in 15 requests in tool_use (8 answers with `tool_calls`), needed 0 repair turns there vs 2
  in plan_only, and had 3 (plan_only) and 2 (tool_use) answers cut off at the output limit, mostly by reasoning.
- Symbolic metrics of the final drafts: 102 metrics compared per pair; 77 (Qwen), 72 and 76 (Claude) differ between
  the variants (`real-comparison-20261201.json`). Because only 7 of 140 windows came from the provider, and both
  variants differ in which windows were ingested, these deltas do not isolate an effect of tool use.

## What reached each endpoint (complete list)

Every request is one line in the run's `wire.jsonl` (dispatch before sending, result after). Totals:

- 127.0.0.1:1234 `POST /v1/chat/completions` (`qwen/qwen3.8-27b`): 9 (plan_only) + 15 (tool_use) = 24 requests, all
  answered with HTTP 200; request ids `chatcmpl-...` in the wire logs. Before these, setup runs of the same tool (not
  kept as evidence, loopback only): an aborted full-study start with two workers (3 requests: 1 ok, 2 HTTP 400 engine
  error); a 7-window probe with two workers (at least 2 requests, one HTTP 400, one ok; its log was overwritten); a
  7-window probe with one worker (4 requests, all HTTP 200, one cut off without an answer); a probe of a `/no_think`
  system-prompt suffix (3 requests, 2 answered with reasoning still produced, 1 in flight when stopped; the suffix was
  not used).
- api.anthropic.com `POST /v1/messages` (`claude-opus-5-5`, first key-file account): 10 + 10 + 9 + 11 = 40 requests,
  all HTTP 200, request ids listed in the wire logs and in `../real-runs-20261201/spend.md`; no model listing, no other
  path.

## Cost (Claude; price source and computation)

Price source: https://platform.claude.com/docs/en/about-claude/pricing, read 2026-12-01 - Claude Opus 5.5: input 4,
5-minute cache write 5, cache read 0.20, output 20 USD per million tokens.

Before each request the wire guard computed the worst case ((pessimistic input estimate + 400) tokens x 5 USD/MTok +
4096 x 20 USD/MTok, about 0.085-0.090 USD) and refused it if the durable total plus in-flight worst cases plus this
worst case would exceed the run's cap (4.00 USD total for the first plan_only run, 8.00 USD total for the others, both
below the 10 USD owner cap); the chain's MG-176 budget layer enforced the remaining amount independently. Nothing was
refused. Charged from reported usage: 0.279036 + 0.382172 + 0.261712 + 0.414284 = **1.337204 USD** for MG-375 (input
49826, output 56895 tokens). Running total for all targets: `../real-runs-20261201/spend.md`.

## Limitations

- 7 of 140 windows per run, one run per variant on Qwen and two on Claude: too small to estimate an effect of tool
  use; the numbers describe these runs only.
- Claude ran at effort low with max_tokens 4096; other settings may change tool use and truncation.
- The system prompt is supplied by this harness (identical for both variants); the workflow's own window request has
  no format description.
- The full Qwen comparison (all 140 windows) was not run because of the measured time; to run it:
  `real_validation fullsong --provider local --variant plan_only --out <dir> --target MG-375/qwen/plan_only` and the
  same with `--variant tool_use` (QT_PLUGIN_PATH set to the Qt plugins directory).
