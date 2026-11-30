# Research: MG-181 Actual provider smoke

Sources were read on 2026-11-30. Facts below are living facts and are re-verified by the real run itself (the
model listing and the response are the final authority).

## R1 Authentication and headers

- Source: official API overview, https://platform.claude.com/docs/en/api/overview (read 2026-11-30).
- Claim: direct HTTP requests send `Authorization: Bearer <token>` where the token is an access token or a
  Developer API key; `x-api-key` is a legacy fallback; `anthropic-version` is required (example `2026-10-21`);
  `anthropic-workspace-id` is needed with a key scoped to the whole organization; responses carry `request-id`.
- Decision: reuse the MG-168 adapter headers unchanged (Bearer, `anthropic-version: 2026-10-21`); no workspace
  header (the owner's Console key resolves to its own workspace). If the provider demands a workspace, the typed
  failure is recorded and the run stops (no retry).
- Limitation: the key type is the owner's statement ("the keys are compared, they are the same").

## R2 Model listing

- Source: API overview (Models API `GET /v1/models`, `after_id`/`before_id` pagination, `has_more`).
- Decision: one `GET /v1/models?limit=100` through the guarded transport (method GET, same policy, TLS and size
  rules as the Messages call); only `data[].id` is read; `has_more` is recorded. No second page is requested
  (budget: exactly one listing).
- Approved ids: `claude-opus-5-5` or a dated snapshot `claude-opus-5-5-YYYYMMDD` (spec FR-012). Anything else
  blocks the run before a plan request.

## R3 Reasoning effort and the output cap

- Source: Claude API reference for the current models (official SDK skill documentation, cached 2026-11-03, and the
  API overview): on Claude Opus 5.5 thinking cannot be disabled (adaptive by default), effort is set with
  `output_config.effort` (`low`..`max`, default `medium`), and `max_tokens` bounds thinking plus visible output.
- Decision: add an optional `effort` to the Claude adapter configuration (empty = field not sent, so every existing
  request body is byte-identical); the smoke sets `low` so the plan JSON (about 300-500 tokens in MG-128) fits in
  the approved 2048-token cap. A `max_tokens` stop is not repaired (MG-173) and becomes an honest fallback.
- Alternatives: raising the cap (outside the approval, rejected); no effort (risk of a truncated reply, rejected).

## R4 Prices

- Source: no prices are shipped (MG-176 rule); the owner has not entered prices.
- Decision: cost per attempt via `estimateCost` with the empty price table; the evidence line reads
  "price not configured" and records all token counts. Prices are never taken from documentation automatically.

## R5 Local Qwen

- Source: MG-128 real run (`.autonomy/evidence/MG-128/real-run/`), LM Studio facts in
  specs/178-mg-178-local-qwen-lm-studio/research.md; model card Qwen/Qwen3.8-27B (apache-2.0) as stated by the owner.
- Decision: same settings as MG-128 (loopback endpoint, max output 4096, timeout 900 s, 2 attempts).

## R6 Evidence hygiene

- Decision: the evidence writer checks every file it writes against the loaded key and account e-mail (and any
  `sk-ant-` token) and refuses to write a file that contains one; the run directory is scanned again after the
  run. The plain audit has no transcript; the transcript audit stays in memory to verify the offline replay.
