# Data model

## SpendCount (one per window and way; memory only)

| Field | Meaning |
|---|---|
| booked | the ledger of ended attempts: requests sent, tokens, known cost, attempts of unknown cost |
| reserved | the sum of what is held for requests on their way: requests, tokens, worst-case cost, unknown costs |
| batches | what the Provider studio's batches used, and the estimate of those that are open |

`totals()` is the sum of the three.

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

## A role's outcome

`limitText`: the sentence of the limit that stopped the role's request; empty otherwise. Not written to a record.
