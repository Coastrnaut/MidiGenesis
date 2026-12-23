# Data Model: Operator spend reconciliation (MG-1336)

All amounts are integer micro-USD (`*_micros`); absent values are JSON `null`, never 0.

## JournalRequestDetail (core, from `journalRequestDetails`)

| Field | Meaning |
|-------|---------|
| id | journal reservation id |
| request | the caller's request name (empty = unnamed) |
| pot | the lane |
| kind | `request` or `block` (a block is never reconciled as a request; its requests are, and its unspent remainder is listed per lane) |
| state | `reserved`, `dispatched`, `charged`, `uncertain`, `rate_limited`, `spend_refused`, `not_sent`, `released` |
| worst_micros | the reserved worst case |
| held_micros | dispatched and not finally settled |
| cost_micros | charged cost (0 unless charged) |
| booked_more_micros | person corrections (`opening` lines naming the request) |
| reserved_utc, settled_utc | times of the reserve line and the last settle line (`""` when none) |

`JournalDetails` = { requests (by id order), quarantined count, damaged = quarantined > 0 }.

## Reconciliation state (per request, report)

| Ledger | Usage row | Manifest | State |
|--------|-----------|----------|-------|
| charged | reported | dispatched | `billed` |
| dispatched / uncertain | absent or `-` | dispatched | `unanswered` |
| rate_limited / spend_refused | any | refused | `refused` |
| reserved / not_sent / released | none | none | `released` |
| none | none | replayed | `replayed` |
| none | reported | any | `not_dispatched` |

A charged request without reported usage keeps state `billed` only when the policy books it at its charge; its billed
amount is absent and the lane is a mismatch (`spend.usage_missing`).

## Input files

- **Usage file**: MG-1153 14 columns (`request_id, lane, bound_version, e_micro_usd, input, cache_read, cache_write_5m,
  cache_write_1h, output, size_tier, service_tier, priority_tier, batch_tier, fees`); `-` = not reported.
- **`mg.spend_tariff/1`**: `{schema, dated, rates: {input, cache_read, cache_write_5m, cache_write_1h, output}`
  (micro-USD per million tokens)`, tiers: {batch_tier: {"none": "1/1", "batch": "1/2"}, size_tier: {...}, ...},
  fees: {name: micros}}`. A tier value or fee not listed is unpriced.
- **`mg.spend_accounting_policy/1`**: `{schema, name, cached: "billed_rates"|"uncached", batch:
  "discounted"|"undiscounted", unanswered: "worst_case_held"}`; identified by the SHA-256 of its bytes.
- **`mg.spend_provider_total/1`**: `{schema, read_utc, unit_micros: 1|10000, lanes: {lane: micros}}` typed by the
  operator from the provider's own page.
- **`mg.spend_lane_manifest/1`**: `{schema, lanes: {lane: {dispatched: [ids], refused: [ids], replayed: [ids]}}}`.

## Report `mg.spend_reconcile/1`

`{schema, inputs: {journal, usage, tariff, policy, provider_total, manifest: {sha256}}, tariff_dated, policy_sha256,
requests: [{request, lane, state, billed_micros, booked_micros, expected_booking_micros, uncached_equivalent_micros,
held_micros, difference_micros, findings: [code]}], lanes: [{lane, provider_total_micros, billed_micros,
billed_rounded_micros, difference_micros, booked_micros, held_micros, dispatched, refused, replayed,
manifest_missing: [ids], ledger_missing: [ids], reconciled}], totals: {billed_micros, booked_micros, held_micros},
quarantined, reconciled, findings: [{code, request|lane}]}`; canonical JSON, keys sorted, requests sorted by lane then
request.

Finding codes: `spend.policy_mismatch`, `spend.usage_missing`, `spend.unpriced`, `spend.provider_difference`,
`spend.provider_total_missing`, `spend.unknown_lane`, `spend.manifest_missing`, `spend.ledger_missing`,
`spend.replay_dispatched`, `spend.not_dispatched`, `spend.unnamed`, `spend.ledger_damaged`.
