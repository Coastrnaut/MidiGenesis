# Contract: what is booked when no usage is given

One rule for the window limit, the verb limit, the key limit and the cost record.

| Case | Booked |
|---|---|
| Status 400 to 499 except 408 and 499, kind "refused" (invalid, credential, permission, not found, rate, spend, too long) | 0 |
| Kind "timed out" or "overloaded", any status | worst case |
| Status 500 or above, any kind | worst case |
| No error status, and the request may have left | worst case |
| Stopped by this program before sending | 0 |
| `errored` item of a collected batch | 0 |

Rules:

0. When two rows fit, the worst case wins; only the batch row goes before the others.
1. A failure kind the rule doesn't know is a compile error (existing guard), and at run time the worst case.
2. Reported usage always wins over this table.
3. The worst case is the estimated input plus the output limit, at the price asked for; tokens and cost are booked.
4. The estimate of a turn that goes back with thinking is never below the output tokens of the answer it came from.

## Words (unchanged)

| Where | Text |
|---|---|
| window's attempt list, 0 booked | `error response (HTTP N), no usage reported; assumed not billed` |
| window's attempt list, worst case | `usage not reported; worst case charged; ...` |
| next request over the limit | the existing sentence of that limit |

No new sentence for the person. If the implementation needs one, it is marked for the owner first.
