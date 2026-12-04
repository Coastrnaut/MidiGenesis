# Research: CLI and MCP promote and merge (MG-654)

## R1 Which functions are "the GUI path"?
- Decision: `ws::stageMerge` + `ws::commitMerge` (Edit > Merge from branch, StudioDocument::stageMerge/commitMerge) and
  `ws::stagePromotion` + `ws::commitPromotion` (Edit > Promote candidate, StudioDocument::stagePromotion/acceptPromotion),
  each committed through a DocumentBridge on the target branch after `ws::requireOrigin`.
- Rationale: these are the only code paths the studio uses to store merge and promote versions (src/gui/document.cpp).
- Alternatives: `orch::promoteDraft` (autonomous/collaborative session promotion) needs a session view and is a session
  operation, not a branch merge; out of scope here.

## R2 How is a stale target detected for a stateless CLI?
- Decision: the apply carries the target token the person saw (`--base`, from the preview or `info`/`history`), and that
  token is the base of the service compare-and-commit.
- Rationale: one stale rule for every front end (the service's); a CLI that re-reads the head would never be stale.
- Alternatives: re-reading the head at apply (no stale protection); a lock file across invocations (new state).

## R3 How does MCP get an explicit user action?
- Decision: a launch flag naming the target branch (`--grant-merge BRANCH`) that grants `project.mutate` (embedding
  application grant, MG-196) and registers `song.merge`/`song.promote`; the call's `into` must equal the branch.
- Rationale: Clarification Q1 (explicit flag naming the branch, as user promotion); keeps the default tool listing and
  the existing "no merge tool" process check unchanged.
- Alternatives: always-listed tools denied by policy (changes the default listing); agent-authored merges (the service
  refuses agent writes to main).

## R4 Equality between front ends
- Decision: compare envelope hash, score hash, operation, parent count, second parent and decision kind.
- Rationale: ids and timestamps are generated per run; content and structure are deterministic for identical fixtures.
