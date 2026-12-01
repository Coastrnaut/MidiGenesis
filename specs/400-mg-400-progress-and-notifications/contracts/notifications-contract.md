# Contract: notifications (MG-400)

| Source event | Notice | Severity | Sticky | Banner | Resolved by |
|---|---|---|---|---|---|
| Save state enters Failed | key "save", title "Save failed", happened = error message, safe = "Revision N and everything before it are safe." (or "Nothing has been saved yet."), notSaved = "Your latest change. Paid requests are paused until saving works.", actions Retry save | Error | yes | yes | save state leaves Failed |
| Job finished done | key "job:<id>", "<name>: done" | Success | no | no | - |
| Job finished failed / timeout | key "job:<id>", "<name>: failed" / "timed out", details = message | Error | yes | yes | dismiss |
| Job finished cancelled | key "job:<id>", "<name>: cancelled" | Info | no | no | - |
| Status-bar message (studio2) | key "status:<text>", title = text | Info | no | no | - |

Coalescing: posting an existing key replaces the texts, increments count and marks the notice unresolved again.
Dismiss marks resolved (removed from the banner, kept in history). Job summary text: "<n> running, <n> queued,
<n> failed" (zero parts omitted; "No background jobs" when all zero; done/cancelled/timeout counted but not listed).
No modal window is opened by any of these paths.
