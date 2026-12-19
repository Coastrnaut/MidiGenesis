# Research: MG-3758

- Decision: build on the MG-159 transaction (adjust, regenerate, adjust back), as MG-1492's MCP fill does. Rationale:
  the transaction already gives all-or-nothing, lock refusals and an exact undo snapshot. Alternative: a new transaction
  op (changes the patch format; rejected).
- Decision: refuse locked notes in the window instead of keeping them. Rationale: the ledger asks that a locked bar
  refuses; a fill around kept notes is not what the writer asked.
- Decision: no crash on the next downbeat. Rationale: not in the acceptance; left for later.
