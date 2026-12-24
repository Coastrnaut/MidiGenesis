# Research: MG-4610

- Decision: link the intent inside the persistent budget layer. Rationale: that layer already owns reserve and dispatch, so one place
  orders save-then-send; `recordLinkedIntent` exists for exactly this. Alternative: each studio path records the intent itself
  (rejected: easy to miss a path).
- Decision: verb sends keep the ledger only. Rationale: they have no session task, and a journal intent needs one. Alternative: create a
  task per verb send (rejected: invents tasks the person never assigned).
