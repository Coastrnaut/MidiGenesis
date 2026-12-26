# Contract: booking a proof send

`appendProofBudgetRow(file, row, countFile)` is one step under the record's lock:

1. `proof.budget_none` when the row has no proof.
2. Read the count, then the record. Missing, damaged or fewer sends than counted: `proof.budget_unreadable`; nothing is written and no record is made.
3. Share or total used up: `proof.budget_spent`; nothing is written.
4. Append the row durably on a line of its own. Not possible, or the record is held for more than 10 s: `proof.budget_write`. The row may then stand in the record in part or whole, and counts.
5. Note the new number of sends in the count file. A failure here refuses nothing; the next booking makes up for it.

Any error: the caller starts nothing. The Claude Code route gives `cli.proof.budget_spent` for step 3 and `cli.proof.budget_unknown` for the rest, with the reason in the message.

`initProofBudget(file, countFile, madeBefore)` makes the record and its count the first time a proof run is chosen. It refuses with `proof.budget_unreadable` when the record is missing although it was made before.

`readProofBudget(file, missingIsEmpty, countFile)` gives bookings and cut-off lines in order, or `proof.budget_unreadable` with the file name, the line and what the person can do.
