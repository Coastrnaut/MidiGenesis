# MG-494 real crash-resume: evidence notes

Tool: `real_validation resume|resolve` (tests/tools/real_validation.cpp, developer tool, never run by CTest), Release
build on this branch (base f021e8c7 plus the tool commit). Each phase is a separate process on one SQLite project file
(created in the agent's scratch directory, not committed); the deliberate kills use `TerminateProcess` (no destructor,
close or flush runs).

Run directories (each phase: `result.json` when the process survived, `wire.jsonl` = every request it dispatched,
`*.console.log`; `durable-records.jsonl` = the `toolloop.*` events, ledger attempts and audit rows of the project
file after the last phase, ids, codes and digests only):

- `real-qwen-20261201T1610Z/` - local `qwen/qwen3.8-27b` (LM Studio, http://127.0.0.1:1234, loopback only).
- `real-claude-20261201T1615Z/` - Claude `claude-opus-5-5`, first key-file account, effort `low`, max_tokens 1024.

## Owner approval (given in chat on 2026-12-01)

"Qwen + capped Claude": run the pending real-model sub-gates on local LM Studio `qwen/qwen3.8-27b` and on the Claude
API with a hard total Claude spend cap of 10 USD across all targets; Qwen first; Claude only if budget remains and kept
small.

## What was run

The task is a durable MG-494 tool loop (`ws::runDurableToolLoop`) of the `bass_specialist` role over the 20-bar
session-mode song, with the role's curated MCP tool set from the MG-361 table (5 strict tools: `song_read`,
`generator_bass`, `harmony_voicing`, `rhythm_groove`, `song_propose`; read/analyze/propose only), through the MG-482
factory chain with the durable retry owner, the MG-485 workspace budget, the MG-490 workspace audit and the MG-493
failover policy. Read/analyze tools are declared safe to repeat; `song_propose` is not.

| Phase | What happens | Qwen | Claude |
|---|---|---|---|
| 1 | fresh project; process killed inside the first tool handler (after `turn_answered` and `tool_started` were committed) | exit 99; 1 request sent (turn 1, answered with a `song_read` call) | exit 99; 1 request sent (turn 1, `song_read` call) |
| 2 | reopen; process killed 1.5 s (Qwen) / 1.0 s (Claude) after turn 2 was dispatched (after `turn_dispatched` was committed) | exit 99; the interrupted `song_read` ran again (repeat-safe), turn 2 dispatched, answer lost | same |
| 3 | reopen and resume, no decision | status `decision_needed`, unknown turn 2, provider calls 0, transport attempts 0, replayed turns 1, replayed tool results 1 | identical |
| 4a | an agent tries to resolve the unknown turn | refused `ws.toolloop.not_permitted` | refused `ws.toolloop.not_permitted` |
| 4b | the person retries without acknowledging a possible duplicate charge | refused `ws.toolloop.confirmation` | refused `ws.toolloop.confirmation` |
| 4c | the person retries with the acknowledgement | ok, status `in_progress`, transport attempts 0 | ok |
| 5 | reopen and resume | turn 1 and the tool result replayed, turn 2 re-sent once (`resent_after_unknown` true, `send` 2), finished ok; provider calls 1 | identical |
| 6 | reopen a finished loop | provider calls 0, transport attempts 0, replayed turns 2, replayed tool results 1, same final text size | identical |

Durable record sequence (both providers): `started, turn_dispatched(1), turn_answered(1), tool_started(song_read),
tool_started(song_read) [phase 2 rerun], tool_result(origin ran), turn_dispatched(2, send 1), turn_resolved(user, retry,
acknowledged, billable), turn_dispatched(2, send 2, resent_after_unknown), turn_answered(2, new_answer), finished(ok)`.

Neither model called `song_propose`, so the "lost propose result answered with is_error" path was not exercised
against a real model (it is covered by the offline matrix). No proposal was staged.

## What reached each endpoint (complete list)

127.0.0.1:1234, `POST /v1/chat/completions`, model `qwen/qwen3.8-27b`, max_tokens 8192, 5 tools offered:

1. phase 1 turn 1 - ok, id `chatcmpl-g0xgqkg6kxx1flajd5xan`, finish `tool_calls`, input 1551 / output 90 / reasoning 59, 3181 ms.
2. phase 2 turn 2 (send 1) - dispatched 16:05:26.125Z; the process was killed 1.5 s later; no answer recorded.
3. phase 5 turn 2 (send 2, the person's retry) - ok, id `chatcmpl-08okabr7bj1bjxvplpbpe3m`, finish `stop`, input 2489 /
   output 1693 / reasoning 1492, 25176 ms.

api.anthropic.com, `POST /v1/messages`, model `claude-opus-5-5`, max_tokens 1024, effort low, 5 tools, no streaming:

1. phase 1 turn 1 - 200, request id `req_011ChbHxcjB3gDw6yeFRLLDQ`, stop `tool_use`, input 2106 / output 49, 4956 ms.
2. phase 2 turn 2 (send 1) - dispatched 16:07:10.999Z; the process was killed 1.0 s later; no request id or usage
   received (outcome unknown; may have been processed and billed by the provider).
3. phase 5 turn 2 (send 2, the person's retry) - 200, request id `req_011ChbJ14xo22hzvvoej6rTh`, stop `end_turn`,
   input 3271 / output 594, 7560 ms.

Phases 3, 4a-4c and 6 sent nothing (transport attempt counter delta 0, no wire lines). Nothing else was sent.

## Cost (Claude; price source and computation)

Price source: https://platform.claude.com/docs/en/about-claude/pricing, read 2026-12-01 - Claude Opus 5.5: input 4,
5-minute cache write 5, cache read 0.20, output 20 USD per million tokens.

Worst case checked by the tool's wire guard before each send: (pessimistic input estimate + 400) tokens at 5 USD/MTok
+ max_tokens 1024 at 20 USD/MTok; the send is refused if the durable spend total plus in-flight worst cases plus this
worst case would exceed 10 USD (and, independently, the chain's MG-176 budget layer had `maxCost` = the remaining cap).

| Send | Worst case | Charged | Basis |
|---|---|---|---|
| phase 1 turn 1 | 0.034075 | 0.009404 | 2106 x 4 / 1e6 + 49 x 20 / 1e6 |
| phase 2 turn 2 (killed in flight) | 0.034265 | 0.034265 | unknown outcome: charged at the worst case |
| phase 5 turn 2 (retry) | 0.034265 | 0.024964 | 3271 x 4 / 1e6 + 594 x 20 / 1e6 |
| **total** | | **0.068633** | (at most; the killed send's real cost is unknown) |

Running total for all targets: `../real-runs-20261201/spend.md`.

## Findings

1. Saved turns replay with zero provider calls (phases 3 and 6: provider calls 0, transport attempts 0), and the
   unknown turn is never re-sent automatically: it waited for a person's decision, refused an agent and refused a
   billable retry without the duplicate-charge acknowledgement; after the person's decision exactly one request was
   sent. Same behaviour on Qwen and Claude.
2. Defect found and fixed (separate commit with a test): `estimateInputTokensUpperBound` ignored tool calls and tool
   results, so the reservation for the re-sent turn 2 was 2357 input tokens while the provider reported 3271 (Claude)
   and 2489 (Qwen); the workspace ledger marked both attempts `overrun`. The estimate now counts them. The cap was not
   at risk in this run (the actual cost stayed below the worst case because `max_tokens` dominated).
3. Defect found and fixed (separate commit with a test): the MG-490 workspace audit refused every real exchange
   (`ws.audit.text`, found through the chain's `auditFailures()`): the real adapters are named
   `claude@api.anthropic.com` / `openai-compatible@127.0.0.1:1234` and audit labels may not contain '@'. The scripted
   mocks of the offline gates are named without '@', so no test saw it. These two runs therefore have 0 audit rows
   (`durable-records.jsonl`); the provider requests themselves are fully listed above from the wire log. The name is
   now stored with '/' as separator; see the rerun note below.
4. After reopening, the killed send's workspace ledger attempt is still `dispatched` (reserved 29908 micro-USD): this
   harness does not run the app's open-time reconciliation that marks such attempts uncertain; the durable loop record
   (`decision_needed`) is what blocked the resend.

## Limitations

- One short loop (two turns, one tool call) per provider; no proposal was made, so the propose-loss path is not shown
  with a real model. Not a quality evaluation.
- The second answer after the retry may differ from the lost one (model nondeterminism); the run reports
  `resent_after_unknown` and the record carries `send` 2.
- The project files are not committed (they hold the local song and model answer blobs); the committed
  `durable-records.jsonl` lists every loop record, ledger attempt and audit row with ids, codes and digests.

## Rerun on Qwen after the two fixes (`real-qwen-20261201T1650Z-r2/`)

Same six phases on a fresh project file with the fixed estimate and audit (Qwen only, no cost):

- 127.0.0.1:1234 received: phase 1 turn 1 (`chatcmpl-h9z6slsfpec7car0wku2e`, finish `tool_calls`, input 1551 /
  output 87 / reasoning 56, 1680 ms); phase 2 turn 2 send 1 (dispatched 16:15:38.929Z, killed 1.5 s later, no answer);
  phase 5 turn 2 send 2 after the person's retry (`chatcmpl-j7llnx10qwevs10qk8eyd`, finish `stop`, input 2488 / output
  2034 / reasoning 1832, 28303 ms). Nothing else.
- Phase 3: `decision_needed`, provider calls 0, transport attempts 0; resolve by agent `ws.toolloop.not_permitted`,
  without acknowledgement `ws.toolloop.confirmation`, person with acknowledgement ok; phase 5: replayed 1 turn and 1
  tool result, 1 call, `resent_after_unknown` true, finished ok; phase 6: provider calls 0, transport attempts 0.
- Workspace audit: 2 rows (`openai-compatible/127.0.0.1:1234`, both completed, request ids and the 5 offered tool
  names), 0 audit failures. The killed send has no audit row (the process died before its answer).
- Reservations: the re-sent turn 2 now reserves 3325 input tokens for an actual 2488 (no overrun).
