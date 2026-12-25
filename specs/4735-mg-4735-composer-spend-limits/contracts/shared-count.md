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
| no room | it could go past your request limit of 50 (used 50, this request up to 1); nothing was sent. The limit is set in AI settings (Provider parameters) |
| part is on its way | ... (used 50, this request up to 1, with a request that is still on its way); nothing was sent. ... |
| the model has no price | your cost limit of 5 USD cannot be checked: this model has no price; nothing was sent. The limit is set in the Provider studio (Cost and budget) |
| an earlier request had none | your cost limit of 5 USD cannot be checked: an earlier request has no known price; nothing was sent. Remove the limit in the Provider studio (Cost and budget), or open the studio again to start a new count |

Kinds: "request", "token", "cost". The composer session adds: "2 role(s) were done offline (composer, drummer), because a request was not sent: <sentence>. It is not asked again."
