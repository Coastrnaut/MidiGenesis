# Data model: MG-462 Offline fallback choice

Derived only; nothing new is stored.

## OfflineFallbackOffer

| Field | Meaning |
|---|---|
| key | task id text, or the pause's provider attempt id text when the offer has no task |
| task, session | the unfinished task and its session (absent for a pause-only offer) |
| role | task role, or the pause attempt's role |
| providerProfile | current profile (never `offline`) |
| sources | `task_failed`, `task_interrupted`, `task_uncertain`, `provider_paused` (one or more) |
| pauses | provider attempt ids of pending pauses this choice resolves |
| target | always `offline` (constant; no remote target exists) |
| label | fixed: "Continue offline with native algorithms" |
| failure | fixed text naming the sources (e.g. "provider paused: rate_limited") |
| consequence | fixed: no request is sent; earlier candidates are kept; the task runs offline next time |
| blocked, blockedReason | blocked when an unknown-outcome request or loop turn of the task is open, or the task is uncertain |

Order: task offers in session order then task order; then pause-only offers, oldest first.

## OfflineChoiceOutcome

| Field | Meaning |
|---|---|
| assignment | the new MG-360 assignment version (task offers) |
| resolvedPauses | pauses resolved as `continue_offline` by this choice |
| skippedPauses | pauses that another path had resolved meanwhile |

## Effects of a choice (state)

task assignment: profile X -> `offline` (version + 1, actor user, reason "resume: continue offline");
pause: pending -> resolved (`continue_offline`). Candidates, proposals, decisions, revisions, branch heads, budgets:
unchanged.
