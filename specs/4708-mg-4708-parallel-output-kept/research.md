# Research: MG-4708

## R1. Store merged_draft conflicts always
- **Decision**: yes; MG-373's clarification says conflicts are stored "so the work is not lost". The option was meant
  for merged results only (full_song_workflow.cpp:866 comment).

## R2. Settle cap
- **Decision (lead decision 2026-12-25, reversible)**: charge the reported usage uncapped, so spend is never
  under-counted and MG-373 FR-007 holds; record the output above the request's limit as `overreported_tokens` beside
  the charge.
- **Alternative rejected**: cap the output part at the limit (the first brief's reading); it could under-count a real
  bill and contradicts MG-373 FR-007.

## R3. Worst case without a limit
- **Decision**: model maximum from the capability fingerprint, else 128000 (largest limit any path allows,
  `include/midigenesis/ai/factory.h:71`).
- **Alternatives**: 64000 (`kMaxRequestOutputTokens`): smaller than the factory's allowed limit, so not a worst case.

## R4. Workspace layer settle
- **Decision**: reservation only in this id; its settle (already uncapped) and record format unchanged.

## R5. Where the model maximum comes from
- **Decision (lead decision 2026-12-25)**: an optional `fingerprintMax` constructor argument of `SharedBudgetProvider`
  (default unknown → 128000). Alternative: a `ParallelOptions` field; rejected because the budget provider is built by
  callers outside `runParallelBatch` (`full_song_workflow.cpp:716`, `concurrent_realisation.cpp:79`).
- Product window requests already set limits (4096 defaults), so the worst case does not refuse them (FR-006).
