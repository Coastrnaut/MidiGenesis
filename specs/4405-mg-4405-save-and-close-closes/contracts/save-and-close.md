# Contract: Save & close in Run controls (MG-4405)

| # | Situation | Outcome | Test |
|---|---|---|---|
| 1 | run in progress (also: cancelled in Run controls, or not started), press the button | an active run paused, window closed, newest record `close`, no question at the next start | closesTheStudio |
| 2 | an edit right before the press | the edit is in the song after reopening | closesTheStudio |
| 3 | the closing asks and the person goes back | window open, no `close` record, Run controls say so | staysOpen |
| 4 | then a stop without closing, with typed text | asked at the next start, the text is offered | staysOpen |
| 5 | pausing or recording fails | window open, "Not closed: <reason>" | notSaved |

Texts of Run controls:
- while closing: "Saved. The studio closes now." and, as before, what was still running and what waits for a decision.
- window stayed open: "Saved, but the studio stayed open." and, when the run is paused, "The run is paused; Resume goes on."
