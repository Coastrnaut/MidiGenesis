# Data model: MG-4354

Nothing new is stored. All of this lives in memory.

| Item | Belongs to | Content | Rule |
|---|---|---|---|
| limits that hold now | the window, read from the settings file at each question | requests, tokens (input and output together), cost, output tokens of one request, the names of lost limits | for each the stricter of all places where it is set; 0 = none; a lost limit refuses |
| count of a page and way | the window | attempts with requests, tokens, known cost, "an unknown cost is among them" | begins at 0 when the window opens; only grows; a request is entered before it leaves |
| output limit of a song | one song being made | the limit when it started | what holds for a request is the smaller of this and the limit now |
| limits in the table | the cost panel | the limits that hold now for the AI chosen now | shown for the present window's period only |

Counts of one window: Create page, Compose, composer's session, AI verbs; each for Claude and for the local model. The test buttons keep the count they have (MG-4287).

Row of the table for the present period: *booked* = settled + held; *left* = limit - booked, never below 0; "at most" when an unknown cost is among them.
