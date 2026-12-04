# Contract: result.json and result.md (midigenesis.r6.result.v1)

| outcome | required |
|---|---|
| support, null, contrary | primary.estimate (number); primary.mde (number for contrast; number or `not_applicable...` string otherwise); primary.interval [lo, hi] for contrast; primary.p_raw in [0,1] for contrast |
| not_estimable | reason (non-empty), coverage (non-empty list of rows) |
| not_run | reason (code[: detail]) |

- No key in `primary` matches `holm|adjust` (case-insensitive): raw p only; Holm runs in R6-090.
- `paper_consequence` = the entry's "Back to the paper if supported|null|contrary" text for those outcomes.
- result.md never uses the words "null" or "not distinguished" for not_estimable or not_run; for support/null/contrary
  it states "MDE at the achieved n".
