# Research: MG-4017

## R1 Where can the person set the limit?

- Finding: `RoleConfigPanel::configuration()` already carries a saved limit along, and no window or command writes one. `RoleConfigService::save`
  checks it (`orch.roleconfig.budget`) and each run reads it (`roleInputMultiples`, `roleProviderBudget`).
- Decision: a number field in Role settings. Rejected: an option of `studio role run`. It would hold for one run only, and the window would
  still have no way in.

## R2 How is a number out of range refused?

- Finding: a number field that ends at 64 turns 65 into 64 without a word.
- Decision: the field takes 0 to 999. The preview then lists the problem with the program's own message and Save stays off, as for output tokens
  from 1 to 255 today.

## R3 What is the estimate of a call?

- Finding: MG-1375 compares the reported tokens with the reserved ones; for input the kept context belongs to them. The mark "(used more than
  reserved)" in the State column comes from the ledger and leaves the kept context out, so the two can differ.
- Decision: the new column follows MG-1375's rule through one shared function. The ledger's mark stays; research asked for a new id for it.

## R4 Which figures stand in the sentence?

- Decision: count, comparable calls, largest, median and 95% value, as research asked ("a mean alone hides a few large overruns"). The mean
  is left out.
