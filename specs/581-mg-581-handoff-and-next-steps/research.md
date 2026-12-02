# Research: MG-581 Handoff and next steps

No new external source (feature map rationale). Inputs: the ledger (states, real-validation notes, divergence notes),
Round 3 evidence READMEs and research notes (limitations), MG-551 gate manifest, MG-568 failure register, MG-570 CI
report, MG-571/MG-579/MG-580 outputs, CLAUDE.md resume procedure, existing checkpoint format.

## D1 Live-ledger completeness instead of a frozen list

- Decision: the checker derives open work and owner actions from the ledger at check time.
- Rationale: "no active task lost" must hold while the lead keeps recording; a frozen list would either go stale or
  need editing after every record.

## D2 Limitations need evidence paths

- Decision: each limitation row cites an existing file.
- Rationale: constitution VI (no unsupported statements); a limitation without a source cannot be re-verified.

## D3 Checkpoint newest by name

- Decision: `YYYY-MM-DD-NN.md`, newest by lexical order, matching the existing six checkpoints. The newest must have
  a "Next action" line; the handoff checkpoint (2026-12-01-01) links the handoff and carries the resume command.
- Rationale (convergence T012): requiring every later checkpoint to repeat the handoff link would make the lead's
  next checkpoint in the usual format fail `governance.handoff`.
