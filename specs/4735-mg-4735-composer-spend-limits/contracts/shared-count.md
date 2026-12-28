# Contract: one count, the stricter limits, one sentence

| Item | Contract |
|---|---|
| Limits | for requests and tokens the smaller nonzero value of the Provider studio and the parameters page; for cost the Provider studio's; 0 is no limit |
| Members of the count | AI song flow with its AI actions, AI verbs, composer session, Generate > Compose, Test connection, status check, batches |
| Not a member | Claude Code (its own usage guard) |
| One sender | a provider object sends one request at a time and holds at most one estimate; every page builds its own provider objects |
| Lifetime | from the opening of the window to its closing |
| Refusal codes | `budget.requests`, `budget.total_tokens`, `budget.cost`, `budget.price_missing`, `budget.limits_unconfirmed`: unchanged here; MG-4354 adds two for a cost that cannot be checked |

**The sentence** (`ai::limitReachedText`; the page puts its own beginning in front, for example "Not sent: "):

| Case | Text |
|---|---|
| no room | it could go past your request limit of 50 (used 50 since this window opened, this request up to 1); nothing was sent. The limit is set in AI settings (Provider parameters) |
| part is on its way | ... (used 50 since this window opened, this request up to 1, with a request that is still on its way); nothing was sent. ... |
| a batch is open | ... , with a batch that is still open); nothing was sent. ... |
| the model has no price | your cost limit of 5 USD cannot be checked: this model has no price; nothing was sent. The limit is set in the Provider studio (Cost and budget) |
| an earlier request had none | your cost limit of 5 USD cannot be checked: an earlier request has no known price; nothing was sent. Remove the limit in the Provider studio (Cost and budget), or open the studio again to start a new count |
| an open batch has none | your cost limit of 5 USD cannot be checked: an open batch has no known price; nothing was sent. Get its results in the Provider studio, or remove the limit in the Provider studio (Cost and budget) |
| a billable model has no price and none was allowed | no price for the billable model '<name>'; nothing was sent. Enter its price in the Provider studio (Cost and budget), or allow sending without a price there |
| a batch passes the cost limit only when counted as if nothing were cached | counted as if nothing were cached, it could go past your cost limit of 5 USD (used 4.9 since this window opened, this request up to 0.2); nothing was sent. The limit is set in the Provider studio (Cost and budget) |
| the parameters page cannot be read | the limits in AI settings (Provider parameters) cannot be read; connect the model again there; nothing was sent |
| the request limit of one connection | it could go past your request limit of 5 (used 5 on this connection, this request up to 1); nothing was sent. The limit is set in AI settings (Models panel), or in the page that set the smallest limit: AI settings (Provider parameters) or the Provider studio (Cost and budget). A request that was refused before it was sent is not counted |

Kinds: "request", "token", "cost". The composer session adds: "2 role(s) were done offline (composer, drummer), because a request was not sent: <sentence>. It is not asked again." With different reasons
it adds "The log has the reason of each role." Each change they made has " | made offline: a limit stopped the request" at the end of its row's summary.

Approving such a change, also after a restart, announces "offline engines" as its maker.

Beside the limits, on both pages: "The limits count what all pages of this window used since this window opened. A composer run that is going keeps the limits it started with. Claude Code is not
counted here; it has its own usage limits."
