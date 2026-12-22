# Research: MG-2458

- **R1 Rotation guard input**. Decision: express "only the oldest backup still holds the version" through the
  planner's input. The version is removed from `RotationInput.liveRevisions` and from the newer listings'
  `manifest.snapshot.revisions`, because every later backup also holds the earlier versions. Rationale: discarding a branch is not in scope, and the planner is pure. Alternative: delete
  the branch through cleanup. Rejected because cleanup only removes rejected candidates.
- **R2 Keep count during ticks**. Decision: ticks use the default keep count (7). The guard check plans with keep count 2.
  Rationale: with keep count 2 during ticks, the third tick would rotate the oldest backup out before the guard could be
  observed. That only holds when the oldest backup's versions are all in the live song, and they are.
- **R3 Restore inside the live song**. Decision: `restoreVersion` through a DocumentBridge (MG-386), then `undo()` (MG-379).
  Rationale: this is the person's restore path in the studio.
- **R4 Branch kind**. Decision: `BranchKind::Draft` for "idea". Rationale: it is the edit branch a person works on before
  promotion.
