# Data model: MG-832

- **Cancel state (per provider layer)**: `cancelled` flag; set by `cancel()`; consumed when the send that observed it ends (`resetCancel()` clears adapters below). States: idle -> cancelled -> (send ends) idle.
- **Budget ledger attempt** (unchanged): sent flag, usage, cost; a request cancelled after sending is `sent` with worst-case cost when usage is unreported.
- **Provenance** (+ `lateMillis`, int64, 0 = on time): JSON field `lateMillis` written only when > 0; label suffix "; late answer kept (N ms, deadline M ms)".
- **ProviderBudget** (+ `nowMs` optional clock; `maxMillis` default `kRoleDeadlineMs` = 300000).
- **Composer run**: cancel signal + provider binding per run; `inFlightAtCancel` (bool) for the status text.
