# Data model: MG-2354

## OutcomeGroup
`music_kept | answered_no_music | uncertain_held | refused_before_send | cancelled | not_attempted` (stable names).

## UnitOutcome (input)
| Field | Type | Rule |
|---|---|---|
| name | string | 1..200 bytes, unique within a tally, must be planned |
| response | StructuredResponse | the unit's last attempt |
| sent | bool | the last attempt left this computer (from the budget ledger attempt or the transport) |
| musicStored | bool | the caller validated and stored the music |
| mock | bool | the response came from a mock or replay provider |

## OutcomeTally (output)
| Field | Type | Rule |
|---|---|---|
| denominator | int | = number of planned names, 1..10,000 |
| counts | map group → int | sum = denominator |
| units | map group → list of names | each planned name in exactly one list |
| keptShare | double | counts[music_kept] / denominator |
| mockUnits | list of names | units whose outcome came from a mock |
| heldFailures | list of (name, kind, code) | the uncertain_held units with their failure kind and code |

Errors: `outcome.tally_invalid` (empty or oversized plan, duplicate planned name, outcome for an unplanned or
duplicated name, a pending batch).

## ProviderFailure (extended)
- `held` (bool, default false): set by the in-memory pipeline when the request was sent and `possiblyProcessed`.
