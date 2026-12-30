# Contract: words that tell the states of AI work apart

| Surface | State | Words |
|---|---|---|
| overlay.status | queued, running, waiting_review, staged, approved, rejected, interrupted, uncertain, candidate, not_staged, restaged, withdrawn, applied, done, failed, skipped, unreadable | the stored word itself |
| overlay.status | stale | staged (prepared against an older version) |
| approvals.status (new) | waiting | waiting |
| approvals.status (new) | stale | stale: the song changed |

In the overlay's lines other facts can stand between the status and the phrase in brackets. The approvals list may add words behind the state.
