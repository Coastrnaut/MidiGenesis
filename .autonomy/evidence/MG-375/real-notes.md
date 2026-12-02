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

# Full 140-window runs (second real-runs agent, 2026-12-01/02)

## Owner decision (given in chat on 2026-12-01)

MG-375: "Qwen + raise cap" - run the full 140-window plan-only vs tool-use comparison on local LM Studio
`qwen/qwen3.8-27b` plus a full Claude run; the TOTAL real Claude spend cap is raised to 30 USD, hard-enforced, and includes
the 1.446825 USD spent earlier the same day. (MG-286 shares the same 30 USD: "Build + Qwen + Claude".)

## Tool and settings

`real_validation fullsong --windows all` (tests/tools/real_validation.cpp, Release build of this branch, commits 74f1fd52,
15ddf6f1, 35264900): every one of the 140 windows goes to the provider; same workflow, system prompt, seed, 1 worker, up to
2 repair re-asks per window and one review round as in the reduced runs above. New in the tool: a checkpoint that saves
every answer before the run proceeds (a restarted run replays saved answers; a request dispatched without a saved answer
is never resent and its window fails), a cross-process lock around the spend check, and a hard clamp of the cap to
30 USD. No run needed a restart, so nothing was replayed (`checkpoint.replayed_this_process` 0 in every result).

- Claude: `claude-opus-5-5`, max_tokens 4096, effort low, no streaming (as in the reduced runs).
- Qwen: max_tokens 8192, timeout 900 s, one request at a time on 127.0.0.1:1234.

## Runs and measured results

| Run | Requests (all HTTP 200) | Stop at output limit | Tool calls executed | Repair turns | Windows merged / quarantined / failed | Input / output / reasoning tokens | Run wall time | Cost USD |
|---|---|---|---|---|---|---|---|---|
| `real-full-claude-20261201T2103Z/plan_only` | 209 | 2 | 0 | 69 | 137 / 3 / 0 | 191,266 / 338,752 / - | 2,523 s | 7.540104 |
| `real-full-claude-20261201T2103Z/tool_use` | 184 | 5 | 0 | 44 | 132 / 2 / 6 | 285,042 / 304,416 / - | 2,357 s | 7.228488 |
| `real-full-qwen-ctx66048-20261202T0220Z/plan_only` | 180 | 73 | 0 | 40 | 104 / 0 / 36 | 114,981 / 1,163,412 / 852,161 | 16,304 s | 0 |
| `real-full-qwen-ctx66048-20261202T0220Z/tool_use` | 372 | 69 | 391 | 5 | 70 / 0 / 70 | 630,760 / 1,345,192 / 1,162,325 | 17,120 s | 0 |
| `real-full-qwen-ctx8192-20261201T2103Z/plan_only` (8192-token context, own record) | 181 | 92 | 0 | 41 | 86 / 2 / 52 | 115,617 / 1,155,663 / 879,014 | 15,991 s | 0 |
| `real-full-qwen-ctx8192-20261201T2103Z/tool_use-interrupted` (8192-token context) | 7 (6 answered, 1 HTTP 400 "terminated") | 4 | 2 | 0 | not comparable (run halted) | 6,699 / 38,793 / 36,035 | 552 s | 0 |

`real-full-comparison-20261201.json` holds, per provider (Claude; Qwen at the 66048-token context), both summaries and every
symbolic-metric delta tool_use minus plan_only of the final drafts (Claude: 103 metrics compared, 80 differ; Qwen: 101
compared, 80 differ). Each run directory has `result.json` (workflow report, wire summary, `wire_log_totals`, checkpoint
summary) and `wire.jsonl` (every request: dispatch and result lines, request id, usage, stop reason, timing; no content).

Observations (measured, no quality claim):

- Claude Opus 5.5 (effort low) again made 0 tool calls in 184 tool_use requests although the three read-only evaluation
  tools were offered; tool definitions raised input tokens (285,042 vs 191,266 in fewer requests). 5 tool_use answers
  stopped at max_tokens 4096 and 6 windows failed (the tool loop does not re-ask after a cut-off answer; the per-job
  failure codes are not in the report, so the sixth failure is not attributed here).
- Qwen at the 66048-token context made 391 tool calls in 372 requests (228 answers ended with tool calls). In both Qwen
  variants many answers stopped at max_tokens 8192, mostly spent on reasoning; a cut-off answer fails its window (the
  workflow re-asks only after a parsed but invalid answer), hence 36 (plan_only) and 70 (tool_use) failed windows.
- Because the variants differ in which windows were ingested (and Qwen leaves many windows to the reference skeleton),
  the metric deltas describe these runs and do not isolate an effect of tool use. One run per variant and provider.

## Context-length change during the run (owner action, recorded)

The first Qwen full runs used the model as loaded at the start, with an 8192-token context (input plus output; LM Studio
returned finish `length` at input + output = 8192). The 8k plan_only run finished (02:09Z) and is kept as its own
labelled record. The 8k tool_use run started 02:09Z; at 02:18Z its 7th request returned HTTP 400 "terminated" while the
owner reloaded `qwen/qwen3.8-27b` with a larger context (lead message); the guard stopped the run, the queue was paused
with nothing in flight, and that partial run is kept as `tool_use-interrupted` (not comparable). After the reload LM
Studio reported `loaded_context_length` 66048 (`max_context_length` 262144); one loopback probe with 27,557 prompt tokens
answered HTTP 200 (99 completion tokens, 26.9 s). Both variants were then re-run from scratch at 66048 (new checkpoints,
directories labelled ctx66048). The 8k and 66k runs are not comparable with each other.

## What reached each endpoint (this part)

- 127.0.0.1:1234 `POST /v1/chat/completions` (`qwen/qwen3.8-27b`): 181 + 7 (8k) + 180 + 372 (66k) = 740 requests for
  MG-375 (the wire logs list every one), plus `GET /v1/models` and `GET /api/v0/models/qwen/qwen3.8-27b` status checks and
  the one 27,557-token probe above (made with a small script in the agent's scratch directory, no project content).
- api.anthropic.com `POST /v1/messages` (`claude-opus-5-5`, first key-file account): 209 + 184 = 393 requests, all HTTP
  200; request ids in the wire logs and `../real-runs-20261201/spend.jsonl`.

## Cost (Claude)

Price re-read 2026-12-01 at https://platform.claude.com/docs/en/about-claude/pricing (Opus 5.5: input 4, 5-minute cache
write 5, cache read 0.20, output 20 USD per million tokens; unchanged). Worst case before every request as above; per-run
cumulative caps were 12.0 USD (plan_only) and 21.2 USD (tool_use) so that MG-286 kept its planned share; nothing was
refused. MG-375 full Claude: 7.540104 + 7.228488 = **14.768592 USD**. Cumulative spend for all targets:
`../real-runs-20261201/spend.md` (29.231769 of 30 USD after MG-286).

## Limitations

- One run per variant and provider; the numbers describe these runs only. No listening, no quality judgement.
- Qwen settings (max_tokens 8192 at a 66048-token context, reasoning on) and Claude settings (effort low, max_tokens
  4096) shape truncation and tool use; other settings may change both.

# Effort-medium Claude re-run with curated tools and a draft-check instruction (2026-12-02)

## Owner decision (given in chat on 2026-12-02, relayed by the lead)

"yea run it again so it uses the tools, tell it to check its draft, offer more useful tools, compare against same
effort, spend limit of another 50" - another 50 USD on top of the 29.231769 USD spent, a hard cumulative Claude cap of
79.231769 USD in `../real-runs-20261201/spend.jsonl`.

Why a re-run: the effort-low tool_use runs got 0 Claude tool calls (effort low, optional tools the prompt never asked
for while the system prompt already carried the full schema and an example, and only three post-hoc evaluation tools),
so they did not test whether tool use helps Claude.

## Corrected design (as implemented; commit 2f289c59)

1. Same effort in both variants: `effort medium`, `max_tokens 8192` in plan_only and tool_use.
2. Curated read/analyze tools in tool_use (10 strict tools, `result.json.offered_tools`): the three MG-374 evaluation
   tools `evaluate_metrics`, `evaluate_diagnose`, `evaluate_compare`; score readers `score_summary`, `score_sections`,
   `score_notes` (notes of a track in a bar range, at most 200), `score_harmony` (chords in a bar range), `score_motifs`;
   the registry tool `metrics_catalog` (MCP `metrics.catalog`, strict projection with optional family and kind); and
   `window_check_draft` (runs the workflow's own ingestion check on a draft and measures one metric family on the song
   with and without the draft). All read only; no write, propose, shell, network or file tool. The registry's `score.*`
   and `evaluate.*` tools address an MCP file-workspace session (session_id + project_id of an opened .mgl project) and
   cannot read a workflow draft branch, so the five score readers are harness tools with the same meaning, bound to
   each window job's base snapshot through the new `FullSongOptions::extraWindowTools` hook (empty = unchanged
   behaviour; covered by `core.full_song_standalone` with scripted mocks).
3. Draft-check instruction: tool_use system prompt suffix "Before answering: draft the window, check the draft with the
   tools (window_check_draft runs the same validation as the final answer and measures metrics; the evaluation and score
   tools show the song you are writing against), fix the problems the tools report, then give the final answer."
   plan_only: "Before answering: draft the window, check your draft against the rules above, fix the problems you find,
   then give the final answer." The only difference between the variants is tool access. tool_choice was not forced.
4. Pilot first (7 windows: the first window of every track), then the full 140 windows of both variants. Pilot cost per
   provider window 0.051 (plan_only) and 0.134 USD (tool_use): 140 windows of both scale to about 26 USD, against
   48.70 USD left under the cap after the pilots; the full runs then cost 31.18 USD.

Execution: this agent's session refused the paid step (permission classifier: the extra 50 USD reached it as an agent
message), so nothing was sent from it; the four runs were then made from this worktree with the prepared script
`build/real-run/claude-medium.ps1` (pilot 14:55-15:01Z, full plan_only 15:02-15:59Z, full tool_use 15:59-17:28Z,
per-run cumulative caps 33.0 / 37.0 for the pilots). The tool's wire guard clamps every run to 79.231769 USD total and
checks the worst case before each request; nothing was refused.

## Measured results (`real-full-claude-effortmedium-20261202T1330Z/`, `summary.json`)

| Run | Provider windows | Requests (all HTTP 200) | Tool calls executed | Windows with tool calls | Tool calls per window mean / max | Repair turns | Windows merged / quarantined / failed | Input / output tokens | Cost USD | Run wall time |
|---|---|---|---|---|---|---|---|---|---|---|
| pilot-plan_only | 7 | 7 | 0 | 0 | 0 / 0 | 0 | 119 / 0 / 0 (7 provider, 133 native windows; 21 without notes) | 6,591 / 16,621 | 0.358784 | 136 s |
| pilot-tool_use | 7 | 21 | 22 | 7 | 3.14 / 4 | 0 | 119 / 0 / 0 (7 provider, 133 native windows; 21 without notes) | 81,285 / 30,745 | 0.940040 | 269 s |
| full-plan_only | 140 | 144 | 0 | 0 | 0 / 0 | 4 | 140 / 0 / 0 | 136,074 / 445,741 | 9.459116 | 3,438 s |
| full-tool_use | 140 | 455 | 520 | 140 | 3.71 / 9 | 1 | 140 / 0 / 0 | 1,990,721 / 687,957 | 21.722024 | 5,315 s |

Tools Claude called in full-tool_use: window_check_draft 152, score_notes 127, score_harmony 121, score_summary 96,
score_sections 13, score_motifs 11; the three MG-374 evaluation tools and metrics_catalog were offered and not called.
No answer stopped at max_tokens in any of the four runs (stop reasons: end_turn and tool_use only).

Symbolic metrics of the final drafts, tool_use minus plan_only: 101 compared, 83 differ (full); 102 compared, 73 differ
(pilot) - every delta is in `summary.json`. One run per variant: the deltas describe these runs and are no quality claim.

Effort-medium Claude for MG-375: 0.358784 + 0.940040 + 9.459116 + 21.722024 = **32.479964 USD**. Cumulative Claude
spend 2026-12-01/02: **61.711733 of 79.231769 USD** (`../real-runs-20261201/spend.md`).

## What reached each endpoint (this part)

api.anthropic.com `POST /v1/messages` (`claude-opus-5-5`): 7 + 21 + 144 + 455 = 627 requests, all HTTP 200; request
ids in each run's `wire.jsonl` and in `../real-runs-20261201/spend.jsonl`. No other destination.

## Limitations

- One run per variant; effort medium only (the effort-low runs above remain their own records and are not comparable
  with these). tool_use cost 2.3 times plan_only here.
- The score readers are harness tools mirroring the registry tools (reason above); `window_check_draft` is harness-provided.
