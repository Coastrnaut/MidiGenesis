# Contract: role output limits and the conservative input bound (MG-1374)

## Cut-off tool call (unchanged rule, asserted)

A reply stopped at `max_tokens` or the context limit with any tool call: no handler runs, no proposal is staged, the
role fails with `tool.arguments_truncated`, `Provenance.stop_reason_raw` = the raw value, `truncated_responses` >= 1,
exactly one dispatched ledger attempt, nothing resent.

## Sent output limit

`stepOutputLimit(budget, stepDefault)` = `budget.maxOutputTokens` when `budget.outputLimitConfigured`, else
`min(budget.maxOutputTokens, stepDefault)`. `askProvider` then lowers it only to the provider's declared maximum
(`provider_max`) and `LoopBudgetGuard` only to the loop budget left (`budget_left`). Every sent request appends
`{tokens, source}` to `Provenance.outputLimits`. The ledger reservation's `reservedOutputTokens` equals `tokens`.

## Conservative input bound

| Part | Count |
|------|-------|
| ASCII bytes of system prompt and turn text | ceil(ceil(bytes / 2) x 1.25) |
| non-ASCII bytes anywhere | 1 per byte |
| tool declarations, output schema, tool inputs, tool results, thinking blocks | 1 per byte |
| per turn (+1 preamble) | 16 |
| any tool offered | + 600 |
| other content block type | unmeasurable (nullopt) |

Admission: `BudgetedProvider` with `maxInputTokens > 0` or `maxCost > 0` admits on the bound and refuses an
unmeasurable request with `budget.input_bound_unknown` (limit exceeded, not retryable, nothing sent). The workspace
ledger does the same with `ws.budget.input_bound_unknown` when the session or role budget has an input or cost limit.
Without those caps nothing changes. The heuristic estimate stays in `PreflightEstimate.inputTokens` with its label.
