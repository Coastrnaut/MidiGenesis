# Data Model: MG-1371

## ToolLoopOptions (changed)
| Field | Type | Rule |
|---|---|---|
| budgetNotice | function from `BudgetNoticeCounts` to text, unset by default | set: each results turn carries the text it returns |

`BudgetNoticeCounts` { callsLeft, callLimit, tokensLeft (unset without an output budget, -1 = unknown) }

## Budget line (proposed wording, waits for the owner; the tests use it as their own)
`Budget: <c> of <N> calls left` [ `; about <t> output tokens left` | `; output tokens left unknown` ] `.`
- c: 1..N-1, counts the request carrying it; N = the clamped call limit.
- t: > 0; only when an output budget is set.
- Appears only in results turns sent while `budgetNotice` is set; in `ToolLoopResult::transcript` too (it is part of
  the turn that was sent).
