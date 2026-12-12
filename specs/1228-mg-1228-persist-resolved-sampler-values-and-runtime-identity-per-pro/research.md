# Research: MG-1228

## R1 Storage
- Decision: append-only JSON-lines log via `platform::appendDurable` (the budget journal's durable append).
- Rationale: written before the send without a database transaction; no workspace schema version bump that would
  collide with other parallel branches (0011 is unclaimed but several slots touch the workspace).
- Alternatives: migration 0011 adding columns to provider_audit (audit rows are written after the response, failing
  AC-4's "before the send"); a new table keyed by attempt id (needs the attempt id before the send in every route).

## R2 Which values are "actually sent"
- Decision: per-route resolvers. Compatible (local or approved server): temperature and top_p from the route settings
  (`requested`), top_k and seed `provider_default` unless the caller sets them, max_tokens from the request. Claude:
  all four sampler fields `provider_default`, max_tokens requested; runtime `unavailable` ("cloud provider: weights and
  runtime are not reported"). Source: src/qt/llm.cpp buildChatCompletionsBody sends temperature, top_p, max_tokens.
- Alternatives: reading the serialized body (Qt-only; the core must stay Qt-free).

## R3 Weights hash
- Decision: `sha256File` of the file the caller names (`file`), or the server-reported hash (`server`); a read
  failure gives `unavailable` with the error code. The path is never stored.

## R4 Dispatch-mock fixture
- Decision: AM-1155-DISPATCH (drafts-007) is not in the repository; an in-repo spy provider that counts sends and
  checks that the record exists when its send runs stands in (lead decision, reported).
