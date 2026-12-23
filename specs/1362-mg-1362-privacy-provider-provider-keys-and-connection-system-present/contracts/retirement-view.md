# Contract: retirement line and assumed limit labels (MG-1362)

## Retirement line (row `paramsRetirement`, label "Retirement")

| state | text |
|-------|------|
| scheduled | `Retires on 2027-03-01 (deprecated)` or `Retires on 2027-03-01` when active |
| changed | `Retires on 2027-03-01, changed from 2027-01-15` |
| overdue | `Retirement scheduled for 2026-11-01 is overdue (deprecated)` |
| retired | `Retired: requests to this model fail` |
| not_stated, Claude | `No retirement date stated by the provider` |
| not_stated, local | `No retirement date stated by the local server` |

`retirementView(m, todayUtc)`: `todayUtc` is `YYYY-MM-DD`; the panel passes the current UTC date, tests pass a fixed one.

## Assumed limits (rows `context_tokens`, `model_max_output_tokens`)

- authority `unknown` in `limitsView`: source label `assumed: <parameterSourceLabel>`, accessible description
  "assumed, not stated by the provider".
- authority `provider` or `your_setting`: unchanged text.
