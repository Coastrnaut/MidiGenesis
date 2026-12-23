# Contract: evaluate.diagnose `exempt` (MG-2363)

Request (optional): `"exempt": {"from_bar": F, "to_bar": T}` or `"exempt": {"section": "LABEL"}`.
- Refusals (isError, code mcp.evaluate.exempt, no figures): both forms; neither; only one bar bound; T < F; unknown section.
  F or T below 1 is refused by the input schema (bars are 1..100000), also with no figures.

Result additions only when `exempt` is given:
- `"exempted": {"from_bar": F, "to_bar": T, "section": "LABEL" or "", "count": N}`.
- `flagged` omits every flagged slice with start_bar >= F and end_bar <= T; `flagged_total` is unchanged (all flagged
  slices); `max_flagged` applies after the omission.

Without `exempt` the result is byte-identical to MG-192.
