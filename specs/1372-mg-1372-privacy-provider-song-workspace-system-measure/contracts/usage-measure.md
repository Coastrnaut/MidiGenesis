# Contract: unreported usage measure (MG-1372)

## Session record (Coordinator::toJson, `usage` object)

Existing keys unchanged: `steps`, `provider_calls`, `role_activity`, `tokens_reported`, `input_tokens`, `output_tokens`
(sum of reported output tokens), `findings`, ... . Added only when at least one sent call had no reported usage:

```json
{"unreported_calls": 2, "output_tokens_bound": 2048, "output_tokens_observed": null}
```

## Role provenance (provenanceToJson, `usage` object)

Added only when the role's unreported count is above 0: `"unreported_calls": n`, `"output_tokens_bound": b`.

## Core API (include/midigenesis/orchestration/usage_measure.h, mg_core, Qt-free)

```text
struct UsageMeasure { std::int64_t reportedOutputTokens = 0, outputTokensBound = 0; int unreportedCalls = 0; };
UsageMeasure usageMeasureOf(const SessionUsage& u);
struct IndependentUsage { std::optional<std::int64_t> outputTokens; std::string source; };
struct UsageComparison { std::string verdict; UsageMeasure measure; std::optional<std::int64_t> independent; std::string source; };
UsageComparison compareUsage(const UsageMeasure& m, const IndependentUsage& i);
Json usageComparisonJson(const UsageComparison& c);
std::vector<std::string> usageMeasureProblems(const Json& usage);
```

- `compareUsage`: `not_available` when `i.outputTokens` is empty, negative or the source label is not 1..64 bytes of
  `[A-Za-z0-9 ._-]`; `below_reported` when the figure < reported; `above_bound` when > bound; else `agrees`.
  Sends nothing, reads nothing.
- `usageMeasureProblems`: `bound_as_actual` when `unreported_calls > 0` and (`output_tokens_observed` is a number or
  `output_tokens >= output_tokens_bound`); `bound_below_reported` when `output_tokens_bound < output_tokens`; empty for
  a record without the added keys (old route).

## Unchanged behaviour

- The session output-token stop (`contextFor`, `account`) still compares the reported sum.
- The tool loop's own allowance accounting in `LoopBudgetGuard` is unchanged; it only also counts.

## Test

`backlog.cap_0086.ac01_measure_unreported_token_usage_limit` (program `unreported_usage_check`, tests/privacy_provider.cmake).
