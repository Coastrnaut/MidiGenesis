# Research: MG-2968

## R1 What is "the view switch"

- Decision: `resolveSwitchTarget(service, branch)` plus `pendingWork(service, branch)` and attaching a
  `DocumentBridge` to the target branch - the path MG-382's studio switch uses.
- Rationale: the window's switch calls these; they are the product behaviour to prove.
- Alternatives: driving the studio window (rejected: MG-382 covers the window; this feature is about the history).

## R2 How "writes nothing" is measured

- Decision: a counter read in one read transaction: branch records with heads, the highest version sequence, events
  (all kinds), decisions, proposals, sessions, the latest checkpoint per branch and the named versions.
- Rationale: covers every record kind MG-382 promises not to write; a planted writing switch must change it.

## R3 Cleanup preview on a fresh assistant candidate

- Decision: save an assistant candidate with `saveCandidate`, ask `cleanupCandidates` which are eligible and preview
  those; the plan must not name any version contained in main, the alternative or the promoted alternative.
- Rationale: MG-389 only previews assistant candidates; the person's versions must never appear.

## R4 Undo across sessions

- Decision: record `undoState` of both branches before closing; after reopening (new store and service on the same
  file) compare targets and depths, then undo once on the alternative through a fresh `DocumentBridge`.
- Rationale: MG-379 stores undo state durably; reopening proves it.
