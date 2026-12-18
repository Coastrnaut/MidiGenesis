# Research: MG-3700

## R1. Cause
- The workflow's first write saves a skeleton draft with an empty lock summary. `saveCandidate` compares lock summaries
  first and refuses any difference with "only the person can lock or unlock material", before it looks at locked
  material. Reproduced on the workbench fixture: exit 7, `ws.service.not_permitted`.

## R2. Where to check
- Decision: in `runFullSongWorkflow`, before the first save. Rationale: it is shared by `midigenesis_ws compose` and the
  MCP song tool; refusing there writes nothing. Alternative: rewording `saveCandidate`'s message (rejected: it is the
  general agent-lock guard and does not know what compose meant to change).

## R3. Any lock or only changed locks
- Decision: any lock refuses (spec clarification 1). Compose writes a new song whose lock summary is empty, so even an
  unchanged locked item would lose its lock.

## R4. Exit code
- Decision: `ws.service.locked` through the CLI's existing code table (exit 7). Same exit as today.
