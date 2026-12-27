# Contract: refusals of the AI song page over locks

| Moment | Status line |
|---|---|
| Ask AI for a plan | `Not asked: a plan from this brief cannot keep what is locked in this song: <reason>. Nothing was sent. Unlock it and ask again, or make the new song in a song folder of its own.` |
| Approve plan | `Not approved: the plan cannot keep what is locked in this song: <reason>. Nothing was started or sent, and the plan is kept: unlock it and approve again.` |

`<reason>` is the reason of the composer session (contract of MG-3947): the text of the lock rule, or the compiler's message with the list of
what is locked, or "the region locks of this song cannot be read, so nobody can tell what is protected".

After the first refusal the page stays at its step; the offline planner is not offered; no `planReady`, no request event, no connection asked for.
After the second it stays at the review with the same plan and the same choices; no adoption event, no session.

`composer::standInPlanText(base)`: the MGL text, or "" when the built-in planner cannot plan the brief (then the request goes out).
`ComposerSessionService::lockInTheWayOf(planText)`: the reason, or "" when no lock is in the way (also for a plan with an error of its own).
