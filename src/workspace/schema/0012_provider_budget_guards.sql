-- MidiGenesis workspace schema, migration 0012 (MG-2529 concurrent budget guards). Applied inside one transaction after
-- 0011. Contract: specs/2529-mg-2529-extends-mg-485-provider-budget-ledger/contracts/budget-guards.md.
-- max_call_cost_micros: the session's per-call cost ceiling (NULL or 0 = no cost policy). breaker_threshold: the session
-- call breaker K (NULL or 0 = no breaker). retained_context_tokens: context tokens carried into the attempt's input-token
-- checks (NULL reads 0). Rows written before this migration keep NULL and take the MG-485 route. Additive only: three
-- nullable bounded columns; no table, index or row is dropped or rewritten.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 12;

ALTER TABLE provider_budgets ADD COLUMN max_call_cost_micros INTEGER CHECK (max_call_cost_micros IS NULL OR (max_call_cost_micros >= 0 AND max_call_cost_micros <= 1000000000000000000));
ALTER TABLE provider_budgets ADD COLUMN breaker_threshold INTEGER CHECK (breaker_threshold IS NULL OR (breaker_threshold >= 0 AND breaker_threshold <= 1000));
ALTER TABLE provider_attempts ADD COLUMN retained_context_tokens INTEGER CHECK (retained_context_tokens IS NULL OR (retained_context_tokens >= 0 AND retained_context_tokens <= 1000000000000));
