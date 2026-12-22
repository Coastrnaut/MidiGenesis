# Contract: remote timeout status (MG-2580)

| Failure (remote provider) | Status text | Announcement contains | Retry |
|---------------------------|-------------|-----------------------|-------|
| Timeout | `AI: error (no answer in time), working offline` | `did not answer in time` | offered |
| Network | `AI: error (not reachable), working offline` | `could not be reached` | offered |

Cause name `timeout` (`connectionCauseName`). Retry: one check of the same provider, provider send count unchanged.
