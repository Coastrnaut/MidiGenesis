# Data Model: MG-2299

## ConnectionCause (extended)
- New values: `LocalUnavailable` (id `local_unavailable`, text "local model unavailable"), `LocalSlow` (id
  `local_slow`, text "local model slow").
- Set only when the current provider kind is LocalCompatible.

## ConnectionStatus (extended)
- `lastRequestCancelled` (bool): true after a cancelled failure while a local provider is Connected; cleared by
  connectRequested, connected, failed (non-cancel), budgetStopped, wentOffline and retryRequested.

## Transitions (local provider)
| Event | From | To | Announcement |
|---|---|---|---|
| Network failure | any non-offline | Error / local_unavailable | assertive, names "unavailable" |
| Timeout failure | any non-offline | Error / local_slow | assertive, names "slow" / "did not answer in time" |
| Cancelled failure | Connected | Connected + cancelled mark | polite, names "cancelled", once |
| Cancelled failure | other | unchanged | none |
