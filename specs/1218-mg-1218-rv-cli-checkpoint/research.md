# Research: MG-1218

- Decision: one checkpoint unit per CLI loop, served by re-running the recorded tool calls. Rationale: the CLI is not
  turn-replayable; the workflows only read the loop's text, call count and the handlers' side effects (staged
  proposals, receipts), which the re-run rebuilds offline. Alternative: refuse resume for loops (loses finished work).
- Decision: the checkpoint records its backend. Rationale: owner Q4 (a backend switch is a new attempt). Alternative:
  allow mixed replay (would pool arms, owner Q5 forbids).
- Decision: `--attempt` is recorded, never chosen by the tool. Rationale: the lane driver owns attempt numbering
  (key-switch rule: attempt 2 of the same cell keeps attempt 1's log).
