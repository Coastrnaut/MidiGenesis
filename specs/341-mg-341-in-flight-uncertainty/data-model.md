# Data model: MG-341 In-flight uncertainty

No migration (uses migration 0005 columns).

## Outcome classification

| Attempt state | Journal / candidate | Outcome |
|---|---|---|
| intent | - | never_sent |
| dispatched | - | in_flight |
| uncertain | - | unknown |
| failed | response_state = incomplete | response_incomplete |
| failed | otherwise | failed |
| completed | candidate exists | committed |
| completed | no candidate | failed (inconsistent; never shown as saved) |
| cancelled | - | cancelled |

## Choices (pending decisions: unresolved and outcome in never_sent, unknown, response_incomplete)

| Outcome | Choices | Effect |
|---|---|---|
| never_sent | send, abandon | send: resolution recorded, caller dispatches once; abandon: attempt cancelled (counts 0) |
| unknown | retry, abandon | retry: new intent retry_of old (acknowledgement if billable); abandon: attempt cancelled (keeps counting) |
| response_incomplete | retry, abandon | retry as above; abandon: attempt stays failed, resolution recorded |

Journal fields written: resolution IN ('send','retry','abandon'), resolved_by = actor label (1..32), updated_at; task
status cancelled on abandon, queued for retry.

Events: `attempt.incomplete`, `attempt.resolved` (payload: resolution, actor, retry attempt when present).
