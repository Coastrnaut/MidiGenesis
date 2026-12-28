# Data model

## SpendCount (one per window and way; memory only)

| Field | Meaning |
|---|---|
| booked | the ledger of ended attempts: requests sent, tokens, known cost, attempts of unknown cost |
| reserved | the sum of what is held for requests on their way: requests, tokens, worst-case cost, unknown costs |
| batches used | what the Provider studio's batches used |
| batches open | the estimate of the batches that are held or still open |

`totals()` is the sum of the four.

## States of one attempt

| From | Event | To | Effect |
|---|---|---|---|
| none | the limits have room for the worst case | held | reserved grows (same lock as the look) |
| none | no room | refused | nothing held, nothing sent |
| held | the answer reports its use | booked | reserved shrinks, the reported use is booked |
| held | sent, no use reported, or the connection broke | booked | reserved shrinks, the estimate is booked |
| held | HTTP error (400 or higher), no use reported | booked | reserved shrinks, one request without tokens and cost is booked |
| held | it did not leave the computer | free | reserved shrinks, nothing is added |

Rules: never negative; a lock is not held while a request is on its way or a person is asked.

## Limits

`BudgetLimits` also carries, for requests, tokens and cost, the page where the holding limit is set. Empty for limits that come from no page.
`unconfirmed` names limits that are stored and cannot be read; every paid request is then refused.

## A role's outcome

`limitText`: the sentence of the limit that stopped the role's request; empty otherwise.

## A change of a session

`limitText`: the same sentence, on each change that an offline engine made for a role that a limit stopped; empty otherwise. It is there as soon as the change is stored, also
while the run is going.

## The stored composer session (additions)

| Field | Meaning | When absent |
|---|---|---|
| `offline_roles` | a list of `role` and `reason` (the limit's sentence), at most as many as a session has tasks | no role went offline because of a limit |
| `offline_by_limit` in a proposal | true: a role made this change offline because of a limit | false |

A record written before this feature reads as before, and one without offline roles is written byte for byte as before.
