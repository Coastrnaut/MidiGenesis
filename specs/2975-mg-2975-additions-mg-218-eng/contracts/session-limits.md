# Contract: session limits and refusals

| Case | Result |
|------|--------|
| proposal prepared on another version | invalid, "prepared on sequence N, not the merge base M" |
| trial run fails | invalid, "invalid: " and the reason of the trial run |
| nothing would change | invalid, "invalid: the change has no effect" |
| calls per role = n, no tools | each role makes at most n calls; 0 means offline |
| output tokens left = t | a request asks for at most t; at 0 later roles run offline and the log says so |
| stop from another thread | the role under way ends, the session is cancelled, nothing is staged |
