# Data Model: Live batch route to the Claude API

**Retention statement** (existing `RetentionDisclosure`): `summary`, `facts`, `sourceUrl`, `checkedOn`. For a batch offer
`summary`, `sourceUrl` and `checkedOn` must not be empty.

**Offer** gains `retention`. New refusal codes:

| Code | When |
|---|---|
| `batch.retention_missing` | the route gives no complete retention statement |
| `batch.other_destination` | the batch was sent to another address than the route has now |

**Open batch** gains the address it was sent to (`scheme://host:port`).

**Outcome of a submission**

| What happened | Outcome |
|---|---|
| Refused before connecting: network mode, consent, key, model, payload not approved | refused |
| No byte of the batch left the program | refused |
| Status 400 to 499 except 408 | refused |
| Status 200 to 299, a `message_batch` with a usable name | accepted |
| Anything else | uncertain |

A usable batch name has 1 to 128 letters, digits, `-` or `_`.

**Result line**

| `result.type` | Reported as | Booked |
|---|---|---|
| `succeeded` | the answer, checked like a normal one | reported use |
| `errored` | the provider's error, as for a normal request | 0 |
| `canceled`, `expired` | `batch.canceled`, `batch.expired` | worst case |
| other | `batch.result_type` | worst case |
