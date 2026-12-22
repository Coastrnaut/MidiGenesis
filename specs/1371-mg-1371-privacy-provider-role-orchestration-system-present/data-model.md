# Data Model: MG-1371

## ToolLoopOptions (changed)
| Field | Type | Rule |
|---|---|---|
| budgetNotice | bool, default false | true: each results turn carries the budget line |

## Budget line (text, not stored separately)
`Budget: <c> of <N> calls left` [ `; about <t> output tokens left` | `; output tokens left unknown` ] `.`
- c: 1..N-1, counts the request carrying it; N = the clamped call limit.
- t: > 0; only when an output budget is set.
- Appears only in results turns sent while `budgetNotice` is true; in `ToolLoopResult::transcript` too (it is part of
  the turn that was sent).
