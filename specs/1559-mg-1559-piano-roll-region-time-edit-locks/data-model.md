# Data Model: Time locks and edit locks

## RegionLock (MG-443) + aspect

| Field | Values | Rule |
|-------|--------|------|
| aspect | `all` (default), `time`, `edit` | `region.bad_aspect` for other values, or when not `all` and kinds != notes |

Stored JSON: the seven MG-443 fields; `"aspect"` is added only when not `all` (8 fields). A stored lock with any other
field set is `region.malformed` as before.

## Protected material per aspect (notes on covered tracks)

| Aspect | Notes considered | Compared |
|--------|------------------|----------|
| all | sounding in range | track, id, start, duration, pitch, velocity, articulation, motif (unchanged) |
| time | sounding in range | track, id, start, duration |
| edit | sounding in range before OR after, matched by id | presence, track, pitch, velocity, articulation, motif |

## Refusal item

`region:<id> (time lock; reason: <reason>)`, `region:<id> (edit lock; reason: <reason>)`; full locks unchanged
`region:<id> (reason: <reason>)`.
