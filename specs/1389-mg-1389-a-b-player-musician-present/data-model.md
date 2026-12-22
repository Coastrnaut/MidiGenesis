# Data model: MG-1389

No stored data. Inputs only:

- **PairDecision** (MG-631, unchanged): pair id, outcome (winner_a | winner_b | tie | escalate | provider_failed |
  uncertain | abandoned), flipped, consistent, invalid, verdicts[0..2] (order a_first | b_first, pick a | b | tie | invalid).
- **AbPair** (MG-500, unchanged): aligned lines (B's settings replaced by A's), onlyInB lines.

Derived text:

| Input | Line |
|-------|------|
| no decision | `Judge: no reading loaded for this pair.` |
| decision for another pair | `Judge: the loaded reading is for pair <id>, not this one; no verdict shown.` |
| flipped (two valid, different picks), policy tie | `Judge: tie. The two orders disagree (A shown first: picked <X>; B shown first: picked <Y>).` |
| flipped, escalate | `Judge: tie (sent for a further reading). The two orders disagree (...)` |
| consistent winner | `Judge: A (the original). Both orders agree (...)` / `Judge: B (the candidate). ...` |
| both picked tie | `Judge: tie. Both orders agree (...)` |
| invalid reply | `Judge: no verdict. The reply for <order> was invalid (<code>).` |
| provider failed / uncertain / abandoned | `Judge: no verdict (<outcome>).` |

Labels: `A (original): raw render, its own settings` and `B (candidate): aligned render, N setting(s) changed to A's`
(`no setting changed` when N = 0).
