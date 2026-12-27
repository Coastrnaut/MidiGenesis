# Data Model: Unreported token usage counted at its limit (MG-1372)

## Provenance (per role step, existing struct, two new fields)

| Field | Type | Rule |
|---|---|---|
| `unreportedCalls` | int, >= 0 | sent calls (single path and every sent loop turn) whose response had `usage.reported` false |
| `unreportedOutputBound` | int64, >= 0 | sum of the sent `maxTokens` of those calls |

JSON (inside the provenance `usage` object), only when `unreportedCalls > 0`: `"unreported_calls": n`,
`"output_tokens_bound": reported output_tokens + unreportedOutputBound`. Existing keys `reported`, `input_tokens`,
`output_tokens` unchanged.

## SessionUsage (existing struct, two new fields)

| Field | Type | Rule |
|---|---|---|
| `unreportedCalls` | int | sum over the session's provenances |
| `outputTokensBound` | int64 | `outputTokens` (reported sum) + sum of `unreportedOutputBound` |

Session record `usage` object, only when `unreportedCalls > 0`: `"unreported_calls": n`, `"output_tokens_bound": b`,
`"output_tokens_observed": null`. Absent: observed equals `output_tokens` (all reported) or the record predates this
feature (old route). `tokens_reported`, `input_tokens`, `output_tokens` keep their values and meaning.

## UsageMeasure / IndependentUsage / UsageComparison (new, include/midigenesis/orchestration/usage_measure.h)

| Type | Fields |
|---|---|
| `UsageMeasure` | `reportedOutputTokens` int64, `outputTokensBound` int64, `unreportedCalls` int; `usageMeasureOf(const SessionUsage&)` |
| `IndependentUsage` | `std::optional<std::int64_t> outputTokens`, `std::string source` (1..64 bytes of `[A-Za-z0-9 ._-]`) |
| `UsageComparison` | `verdict` (`agrees` \| `above_bound` \| `below_reported` \| `not_available`), the three figures, `source` |

`usageMeasureProblems(const Json& usage) -> std::vector<std::string>`: `bound_as_actual`, `bound_below_reported`; empty
for a correct or older record.

Worked example (acceptance): two unreported calls, limit 1024 each -> `unreported_calls` 2, `output_tokens` 0,
`output_tokens_bound` 2048, `output_tokens_observed` null.
