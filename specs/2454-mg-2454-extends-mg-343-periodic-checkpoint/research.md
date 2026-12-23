# Research: MG-2454

## R1 Where the two times come from
- Decision: head time = `RecoveryScan::head.revision.createdAt`; draft time = `RecoveryScan::checkpoint->record.createdAt`.
- Rationale: both are already read by `scanRecovery()` (src/workspace/startup_recovery.cpp); no extra store read and no
  new stored field (FR-008).
- Alternatives: a new "draft modified" time inside the draft bundle (rejected: changes the stored bundle and
  `mg.studio.drafts/1`).

## R2 Per-item times
- Decision: items = keys of `DraftBundle::parse(checkpoint->draft)`; each carries the checkpoint id and createdAt. A
  draft that is not a bundle gives no items (as `latestDrafts()` in src/workspace/plan_bridge.cpp treats it).
- Rationale: the store has only `latestCheckpoint()` per branch (include/midigenesis/workspace/store.h:377), no
  checkpoint listing, so the latest checkpoint is the only source; this matches what a recover restores.
- Alternatives: walk older checkpoints per key (rejected: needs a new store query).

## R3 Post-resume checkpoint keeps the drafts
- Decision: `PauseControl::resume` reads `latestCheckpoint(branch)` and writes
  `checkpoint(branch, Stage, <that draft text or nullopt>, Actor::user())` after the requeue and before the
  `session.resumed` event; the id goes into `ResumeReport::checkpoint`.
- Rationale: `latestDrafts()` reads only the latest checkpoint; a checkpoint with no draft would hide earlier drafts.
  The pause path (`pause_resume.cpp:149`) writes a draft-less stage checkpoint today; carrying forward avoids repeating
  that loss after a resume.
- Alternatives: no draft (rejected, loses drafts); checkpoint before the requeue (rejected: the boundary must be after
  the resume, FR-005).

## R4 Age class
- Decision: diff = (draft.ms - head.ms) / 1000 truncated toward zero; 0 -> same, > 0 -> newer, < 0 -> older.
- Rationale: whole seconds (clarification); clock skew is reported, not refused.

## R5 Planted faults
- Decision: each test runs the program with its mode (`ac01`, `ac02`, `ac03`). The program first checks the feature,
  then builds the matching planted MG-343-as-passed case (new fields cleared, or the old resume sequence without the
  checkpoint, rebuilt inside the test) and runs the same assertions on it; it prints `checkpoint_residual_check: OK`
  only when the feature passes and the planted case is rejected.
- Rationale: one test per AC carries its own planted fault, as the backlog `ac0N [fail: planted ...]` acceptance asks
  (pattern: tests/adherence.cmake backlog.r8_359.ac02).
