# Contract: local request status (MG-2299)

Extends specs/590-mg-590-connection-status-and-fallback/contracts/connection-status.md for the local provider kind.

| Failure (local provider) | Status text | Cause id | Announcement contains |
|---|---|---|---|
| Network | `AI: error (local model unavailable), working offline` | `local_unavailable` | "unavailable", "nothing was resent and no other provider was used" |
| Timeout | `AI: error (local model slow), working offline` | `local_slow` | "slow", "did not answer in time", "nothing was resent and no other provider was used" |
| Cancelled (while connected) | `AI: connected, <label>[, <model>] (last request cancelled)` | unchanged | "cancelled", "nothing was resent" |

Remote providers: unchanged (`AI: error (not reachable), working offline` for Network and Timeout; Cancelled ignored).
Invariants: `resendsRequest == false`, `switchesProvider == false`; no failure message text is copied.
