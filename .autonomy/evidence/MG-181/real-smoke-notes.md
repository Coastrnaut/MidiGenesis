# MG-181 real provider smoke: evidence notes

Run directory: `real-smoke/20261130T195150Z/` (tool built in Release at a5b7f1a94e54a680d9039f6de621393a762fcf07).
Console output of the run: `real-smoke-console.log` (key-free; same content as `summary.md` plus the path).

## Owner approvals (verbatim, given in chat on 2026-11-30)

- Local model: "the owner chose to run MG-128 with their local model" - `qwen/qwen3.8-27b` in LM Studio at
  http://127.0.0.1:1234, license apache-2.0 (official Hugging Face card Qwen/Qwen3.8-27B). Loopback only.
- Claude key type: "the keys are compared, they are the same" (Console API keys).
- Claude request: "approved, use opus 5.5". Scope: first account of the key file `claude-api.txt`, Claude Opus 5.5,
  one plan request plus at most one repair turn, 2048 output tokens per turn, plus one model listing.

## What reached api.anthropic.com (complete list)

1. `GET /v1/models?limit=100` - 200, request id `req_011ChZhJSn7dseRg2ry73jNP`, 14 ids, `has_more` false;
   `claude-opus-5-5` listed and used verbatim.
2. `POST /v1/messages` (plan) - 200, model `claude-opus-5-5`, request id `req_011ChZhJTpcx3acbwTRKWwpK`, stop
   `end_turn`, usage input 2729 / output 468 / cache write 0 / cache read 0, 7671 ms. Rejected by the semantic
   check: `plan.instrument: unknown instrument 'string ensemble'`.
3. `POST /v1/messages` (the one repair turn) - 200, model `claude-opus-5-5`, request id
   `req_011ChZhK2mGSgdsLcfgmKzAN`, stop `end_turn`, usage input 3268 / output 391 / cache 0 / 0, 3718 ms. Accepted.

Nothing else was sent. Totals: input 5997, output 859 tokens. Reasoning tokens are not reported separately by the
Messages API; the run evidence shows 0 for them, which means "not reported" (the tool shows this explicitly since
4bd7ae8). Cost: price not configured (no prices entered by the owner; none assumed).
Request parameters: `max_tokens` 2048, `output_config.effort` `low`, structured output schema, no streaming, no tools.

## Outcome

- Claude: accepted after one repair, output validated (schema + semantic checks, composed to MIDI, conformance
  recorded); offline replay of the audit reproduced the MIDI byte-for-byte.
- Local `qwen/qwen3.8-27b`: accepted on the first request (input 695 / output 1837 / reasoning 1250 tokens,
  24575 ms, finish `stop`); replay reproduced the MIDI.
- Conformance only (no quality claim): both model arms keep the key (C major) and the duration (90 s); both picked
  genre `cinematic` where the brief compiles to `classical` (soft item, adherence 0.80); the baseline scores 1.00.

## Known display issue in this run's files

The local section of this run's `evidence.json`/`summary.md` says "0 listing" although the local
`GET /v1/models` was sent (counter not set for the local section). Fixed in 4bd7ae8 (convergence task T016); the
run itself was not repeated (the approval covers one run).

## Checks

- Key-material scan of the run directory: clean (tool scan with the loaded keys and e-mails, plus an independent
  scan for the Anthropic key prefix, e-mail addresses, the system prompt and reasoning fields).
- `cmdkey /list`: no MidiGenesis or test targets. No tool processes left running; LM Studio left running.
- Gate at a5b7f1a: Debug and Release builds with /W4 /WX and 0 warnings; `ctest --preset windows-msvc-release`
  340/340; `ctest --preset windows-msvc-core-debug` 171/171 (logs in this folder). After 4bd7ae8, the targeted
  tests (test_provider_smoke, test_claude_messages, test_hybrid_run) pass in Release and Debug.
