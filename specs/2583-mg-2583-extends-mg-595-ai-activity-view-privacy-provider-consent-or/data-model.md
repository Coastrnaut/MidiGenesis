# Data model: MG-2583 (read model, not stored)

## ActivityCancelled
| Field | Meaning |
|-------|---------|
| session, label, mode | as for ActivitySession |
| cancelledAt | session record update time (UTC text) |
| roles | distinct task roles of the session |
| requestsAfter | provider attempts by those roles, dispatched, created after cancelledAt |
| link | kind session, id = session id |

Text: "<label> - cancelled at <time> - no provider request was recorded after the cancel" or "... - N provider request(s) by its
roles were recorded after the cancel".

## AiActivity additions
- `cancelled`: newest 5 by cancelledAt (then session id), `earlierCancelled`: the rest, counted.
- `empty()` is false when either is non-zero.

## ActivityCost addition
- `unknownUsageAttempts`: dispatched, not released, usage not recorded.
