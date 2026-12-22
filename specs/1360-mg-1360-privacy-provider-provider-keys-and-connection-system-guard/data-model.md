# Data Model: MG-1360

## RealArmBudget (extended)
- `reasoning`: "" (absent: nothing sent, no new keys) | "off" | "low" | "medium" | "high"; other values bench.bad_config.

## Cell (extended; written only when `reasoningSetting` is non-empty)
- `reasoningSetting`: copy of the budget value.
- `usageSplit.state`: "reported" | "not_reported" | "inconsistent".
- `usageSplit.visible`, `usageSplit.reasoning`: integers, present only for "reported".
- `limitReason`: "none" | "reasoning" | "output" | "unknown".
- `emptyArrangement`: bool; true when the compiled song has no note in any track.

Rules:
- "reported" requires every counted response to report usage and a reasoning breakdown, and reasoning <= output for each.
- any response with reasoning > output gives "inconsistent" (other cell fields kept).
- "reasoning" limit reason requires: the ending response stopped on the output limit, had no visible text or tool call,
  and reported a breakdown.

## Pair row (schema mg.bench.reasoning_pair/1)
- `prompt`, `seed`; `off` and `bounded`: {`complete`, `empty_arrangement`, `status`, `stop` (the last entry of the cell's `stop_reasons`), `limit_reason`,
  `usage_split`}.
- Totals per side: `complete`, `empty_arrangement`, and a count per limit reason.
- Header: `arm`, `off_setting` ("off"), `bounded_setting`.
