# Research: MG-588 Automatic provider parameters

Sources: S1030 (List Models), S1032 (Claude models overview), S1033 (Effort). Read once, read-only, 2026-12-01.

## R1 - Prefer the provider's own metadata

- **Decision**: context = `max_input_tokens`, model output maximum = `max_tokens`, structured output =
  `capabilities.structured_outputs.supported`, effort levels = `capabilities.effort.<level>.supported`.
- **Rationale**: S1032 points to the Models API for querying capabilities and token limits programmatically. S1030
  documents these fields.
- **Alternatives**: a hard-coded table only. Rejected: it goes stale with every new model.

## R2 - Fallback family table

- **Decision**: a cited table keyed by the display-name family (e.g. "Claude Opus 4.5"; product sources may hold no model ids, MG-172 guard). Fable/Mythos/Opus/Sonnet/Haiku 5.x and Opus 4.6-4.8 / Sonnet 4.6 have a
  1M context and 128K output. Opus 4.5, Sonnet 4.5 and Haiku 4.5 have 200K and 64K. Opus 4 and 4.1 have 200K and 32K.
  Sonnet 4 has 200K and 64K. Effort applies to the models listed in S1033, and xhigh only where S1033 lists it.
- **Rationale**: the S1032 "All models" table and the S1033 effort level table.
- **Limitations**: the table is a fallback for responses without the fields. It is used only when metadata is missing.

## R3 - Modest defaults

- **Decision**: Claude gets 8,192 output tokens per request, a 120 s timeout, 50 requests and 2,000,000 tokens per
  session. Local gets 4,096 output tokens per request, 300 s and no limit. The per-request output is at most a quarter of
  the context.
- **Rationale**: the owner asked for modest, editable caps. S1033 says `max_tokens` is a hard limit that includes
  thinking. A modest cap bounds cost per request, and the person can raise it in Advanced. 300 s matches the existing
  LM Studio preset (MG-178).
- **Alternatives**: the model maximum (128K per request: expensive by default); no session cap (unbounded spend).

## R4 - Effort default

- **Decision**: "medium" when the model offers it, otherwise not sent.
- **Rationale**: S1033 makes medium the default of the newest Opus (Opus 5.5) and Haiku 5.5, and a balanced cost and
  quality level. On models whose default is high, medium reduces cost. Sending the model default is identical to
  omitting it.
- **Alternatives**: not sending effort (cost varies by model); high (more spend).

## R5 - Local models

- **Decision**: the local server's context length is used, there is no effort, and the server's tools and structured
  output flags are used when reported (on otherwise). Requests are unlimited.
- **Rationale**: local runs cost nothing per token. MG-178 already treats a context of 0 as unknown (no pre-send check).
