# Contract: the song-span check of a reservation

## Ledger (mg_core)
- `ReservationRequest::span` (optional SongSpan). With a span, `reserve()` and `check()` first run the existing admission, then the
  span rule, in the same transaction (reserve) or snapshot (check).
- Span rule, per limit that is not 0, with `used` = the song total since renewal for the span's way (research R2/R3):
  - requests: used.requests + 1 > maxRequests → `ws.budget.song_exceeded`, dimension `requests`, budget `song`.
  - tokens: used.input + used.output + request input + retained + request output > maxTotalTokens → same code, `total_tokens`.
  - cost: request cost unknown, or any counted row's cost unknown → `ws.budget.song_cost_unknown`, `cost`;
    used.knownCost + request cost > maxCostMicros → `ws.budget.song_exceeded`, `cost`.
- Any store error while summing is returned as is (never a total of zero); nothing is inserted.
- Invalid span (prefix, way, places, limits out of range) → `ws.budget.text` / `ws.budget.limits`, nothing inserted.

## Decorator (PersistentBudgetProvider)
- `BudgetBinding::span` is copied into every reservation it builds (`reservationFor`), so adopted reservations (MG-494) carry it.
- `ws.budget.song_exceeded` / `ws.budget.song_cost_unknown` → failure `budget.persistent_refused`, LimitExceeded, message = the
  ledger's sentence unchanged; nothing sent.

## Studio window
- enterInSongRecord sets the span from the chain's limits (`o.budget`, the stricter of the two pages, MG-4735), its places, the
  way of the chain and the currency; the window's own period keeps record-only limits.
- providerProfile of the binding and of the audit port = "<kind>:<profile id>" when derivable (research R3).

## Words (owner texts, plan.md)
- "it could go past your <request|token|cost> limit of N[ CUR] (this song used U in its studio windows so far, this request up
  to W); nothing was sent. The limit is set in <place>"; with a renewal "since the renewal of <yyyy-MM-dd HH:mm> UTC" for "so far".
- "your <name> limit of N[ CUR] cannot be checked: <this model has no price | an earlier request of this song has no known
  price>; nothing was sent. The limit is set in <place>"
