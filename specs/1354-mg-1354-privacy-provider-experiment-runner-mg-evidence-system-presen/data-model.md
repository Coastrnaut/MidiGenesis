# Data model: MG-1354

## Bench run summary (existing `result.json` of `mg_real_run bench`; read only)

Read fields: `command` (must be `bench`), `provider` (text), `model` (requested model, text), `mock` (bool, absent =
false), `wire_log_totals.charged_usd` (number, optional). Nothing else is read.

## Bench cell row (existing `cells.jsonl`, one JSON object per line; one field added)

Read fields: `arm`, `prompt`, `seed`, `model` (served model; may be empty), `requests` (int), `usd` (number).
New: `replayed_requests` (int ≥ 0, ≤ `requests`): saved answers served from the checkpoint during this cell in this
process; 0 without a checkpoint. Absent in older rows (old route: replay `unknown`). A row with
`replayed_requests > requests` or negative is refused (`row`).

## Presented cell (output)

| field | rule |
|---|---|
| arm, prompt, seed | copied |
| served_model | row `model` (empty → the run's requested model, as the bench's song keeper does) |
| requested_model | summary `model` |
| model_label | `mock` if the run is mock; else `provider_reported` if provider is `claude`; else `endpoint_claim_unverified` |
| model_verified | always false |
| model_differs | served_model ≠ requested_model |
| replay | `replayed` (count > 0) / `not_replayed` (count 0) / `unknown` (field absent) |
| replayed_requests | count or null |
| usd | row `usd` |
| counted_in_total | false only for `replayed` |

## Presentation report (`mg.evidence.bench_present/1`)

`schema`, `provider`, `requested_model`, `mock`, `cells` (presented cells in file order), `usd_total` (Σ usd of
counted cells), `usd_replayed_excluded` (Σ usd of replayed cells), `charged_usd_wire` (from the summary or null),
`counts` {`cells`, `replayed`, `replay_unknown`, `model_differs`, `endpoint_claims`}, `note` (`mock: not a result` for
mock runs). Amounts are printed with six fraction digits. No prompt text, answer, request id, key label or path.
