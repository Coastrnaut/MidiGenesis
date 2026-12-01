# MG-496 real provider smoke: evidence notes

Tool: the MG-181 smoke tool `provider_smoke` (tests/tools/provider_smoke.cpp), Release build of revision
f021e8c71a452785142442b34bcb481595945831, run 2026-12-01. Run directories (each with `evidence.json`, `summary.md`,
the hash-only audit, plans and MIDI):

- `real-smoke/20261201T160007Z/` - local model section (and a Claude section blocked before any HTTP exchange, see below).
  Console: `real-smoke-console.log`.
- `real-smoke/20261201T160110Z/` - Claude section (`--skip-local`). Console: `real-smoke-console-claude.log`.

## Owner approval (given in chat on 2026-12-01)

"Qwen + capped Claude": run the pending real-model sub-gates on local LM Studio `qwen/qwen3.8-27b` and on the Claude
API, with a hard total Claude spend cap of 10 USD across all of these runs (MG-496, MG-494, MG-375, MG-286). First
account of the git-ignored key file only; loopback only for Qwen; no other destination besides api.anthropic.com.
(The tool itself still prints the 2026-11-30 MG-181 approval quotes, which it carries as constants.)

## What reached each endpoint (complete list)

api.anthropic.com (first key-file account, `claude-opus-5-5`):

1. Run 20261201T160007Z: the model listing was attempted but TLS could not be initialised in this process (the Qt TLS
   backend plugin path was not set in the shell); the tool reports `net.unreachable: TLS initialization failed`. No
   HTTP exchange took place and no plan request was attempted (the section stops after a failed listing).
2. Run 20261201T160110Z (with `QT_PLUGIN_PATH` set to the Qt plugins directory):
   - `GET /v1/models?limit=100` - 200, request id `req_011ChbHX7dVvYZjAC99iLgDu`, 275 ms, 14 ids, `claude-opus-5-5`
     listed and used verbatim.
   - `POST /v1/messages` (plan) - 200, request id `req_011ChbHX8fm59whX5jmudNH1`, stop `end_turn`, usage input 2729 /
     output 458 / cache write 0 / cache read 0, 5695 ms. Rejected by the semantic check
     (`plan.instrument: unknown instrument 'string ensemble'`).
   - `POST /v1/messages` (the one repair turn) - 200, request id `req_011ChbHXZ7RnYktCTreyUCW1`, stop `end_turn`, usage
     input 3258 / output 394 / cache 0 / 0, 4146 ms. Accepted.

127.0.0.1:1234 (LM Studio, `qwen/qwen3.8-27b`), run 20261201T160007Z:

- `GET /v1/models` - ok, 102 ms (ids `qwen/qwen3.8-27b`, `text-embedding-nomic-embed-text-v1.5`).
- `POST /v1/chat/completions` (plan) - ok, id `chatcmpl-ncwea8hk28scx69bqmsl9`, finish `stop`, usage input 695 / output
  1865 / reasoning 1283, 29663 ms. Accepted on the first request.

Nothing else was sent by this target. Request parameters (Claude): `max_tokens` 2048, `output_config.effort` `low`,
structured output schema, no streaming, no tools. Local: max output 4096, timeout 900 s.

## Cost (price source and computation)

Price source: official Anthropic pricing page https://platform.claude.com/docs/en/about-claude/pricing, read
2026-12-01: Claude Opus 5.5 = 4 USD / MTok base input, 5 USD / MTok 5-minute cache write, 0.20 USD / MTok cache read,
20 USD / MTok output.

- Worst case reserved before the run (the tool allows at most two plan requests of 2048 output tokens): per request
  8000 input tokens at 5 USD / MTok (the highest input rate) + 2048 output tokens at 20 USD / MTok = 0.08096 USD;
  two requests 0.16192 USD. The model listing is not billed.
- Actual from the reported usage: request 1 = 2729 x 4 / 1e6 + 458 x 20 / 1e6 = 0.020076 USD; request 2 = 3258 x 4 /
  1e6 + 394 x 20 / 1e6 = 0.020912 USD; total 0.040988 USD (input 5987, output 852 tokens).
- The smoke tool's own budget line says "cost unknown" because it carries no price table (by design); the computation
  above is from the official prices. Running total for all targets: `../real-runs-20261201/spend.md`.

## Outcome

- Claude: accepted after one repair; validated (schema + semantic checks), composed to MIDI, conformance recorded;
  offline replay of the audit reproduced the MIDI byte-for-byte.
- Local qwen/qwen3.8-27b: accepted on the first request; validated; replay reproduced the MIDI.
- Conformance only (no quality claim): both model arms keep the key (C major) and the duration (90 s); prompt
  adherence 0.80 for both (the baseline 1.00); structure adherence Claude 0.91, local 0.95, baseline 0.87.
- Key-material scan of both run directories: clean (tool scan; independent scan for the key prefix and e-mail-like
  strings found only the provider label `claude@api.anthropic.com`).

## Limitations

- One fixed brief, one run per provider: a smoke of the real pipeline, not a benchmark or quality evaluation.
- The first run's Claude section did not reach the API because of a local shell setting (TLS plugin path); it was
  rerun once with the plugin path set. Nothing was retried at the provider.
- The MG-496 gate's mock scenarios (consent revoke, provider switch, tool loops) are not repeated against real
  providers here; the real crash-resume tool loop is in `.autonomy/evidence/MG-494/`.
