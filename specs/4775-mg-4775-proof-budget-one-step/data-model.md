# Data model: MG-4775

## Booking line (`mg.proof_budget_row/1`, unchanged)

`{"call_number":N,"project_id":"...","proof":"D","schema":"mg.proof_budget_row/1","started_at":T}`

## A line, as read

| Kind | Rule | Counts as |
|---|---|---|
| booking | a whole row with a known proof, also without its line end | one send of its proof |
| cut off | a proper start of a booking line, or only empty bytes | one send of every proof, one in the total |
| damage | anything else | nothing can be counted: refuse |

`ProofBudgetRow.cutOff` marks the second kind; its other fields are empty. `ProofUse {share, total}` is the sum for one proof.

## Proof D report

`budget_cut_off_lines` (number): only there when it isn't 0. `d_sends` and `budget_total` include these lines. `over_cap`: whole D bookings over 4, or a total over 24.
