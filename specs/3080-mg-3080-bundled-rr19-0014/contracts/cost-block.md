# Contract: `studio audit export` cost block (MG-3080)

Request parameter (optional): `reservations`: array (at most 4096) of `{"seq": integer >= 0, "usd_ceiling": number >= 0}`.
Refusal: `studio.usage.reservations` (exit 2) for an unknown seq, a repeated seq or a bad ceiling.

Result: the existing keys plus `cost` (data-model.md, AuditCostReview). Exit codes unchanged (0, 2, 3, 4, 7).
The `--out` JSON-lines bytes are unchanged.
