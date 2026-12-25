# Data model

## SpendCount (one per window and way; memory only)

| Field | Meaning |
|---|---|
| booked | the ledger of ended attempts: requests sent, tokens, known cost, attempts of unknown cost |
| reserved | the sum of what is held for requests on their way: requests, tokens, worst-case cost, unknown costs |

`totals()` is booked plus reserved.

## States of one attempt

| From | Event | To | Effect |
|---|---|---|---|
| none | the limits have room for the worst case | held | reserved grows (same lock as the look) |
| none | no room | refused | nothing held, nothing sent |
| held | the answer reports its use | booked | reserved shrinks, the reported use is booked |
| held | sent, no use reported | booked | reserved shrinks, the worst case is booked |
| held | it did not leave the computer | free | reserved shrinks, nothing is added |

Rules: never negative; a lock is not held while a request is on its way or a person is asked.
