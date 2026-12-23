# Contract: what Generate > Compose does with limits and the song's record

| Situation | Requests sent | Song's record | Result | Notice (one) |
|---|---|---|---|---|
| no limits, song workspace open | as before | 1 entry per request, open before it is sent, then completed | AI plan | none |
| no limits, no workspace | as before | none | AI plan | none |
| request, token or cost limit could be crossed | 0 | no entry | offline song | "... stopped by your ... limit ..., 0 request(s) were sent ..." |
| cost limit set, no price for the model | 0 | no entry | offline song | names the cost limit |
| the entry cannot be written | 0 | no entry | offline song | "... could not be entered in the song's cost record ..." |
| first answer unusable, limit stops the repair request | 1 | 1 entry | offline song | "... 1 request(s) were sent ... nothing more was sent" |
| cancelled while waiting for its turn | 0 | no entry | cancelled | none |

Rules: retries stay off; no approval is asked or assumed; the count is per way and runs from the opening of the window.
The notice keeps the MG-4051 frame: "Compose: the AI plan failed - <note>. The song was made offline with the algorithmic
planner."
