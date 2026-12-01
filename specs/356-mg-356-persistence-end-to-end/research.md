# Research: MG-356 Persistence end-to-end

No new source. Reused: S459 (SQLite "Atomic Commit In SQLite": a transaction appears atomic across a process crash; the
next open rolls back an incomplete one; power-cut behaviour depends on hardware honouring flushes).

## Decisions

- **Decision**: one child per stage, killed after the stage's write returned success. **Rationale**: S459 - acknowledged
  commits must survive process death; killing exactly after acknowledgement tests "no acknowledged result lost".
- **Decision**: compare a fingerprint of canonical state and pending queue, excluding events. **Rationale**: opening a
  store and importing an archive legitimately append audit events; the canonical state must not change.
- **Decision**: stand-in request log as the only "network". **Rationale**: the offline rule; reopening must add no line
  and must not resend an uncertain request.
- **Decision**: sensitivity check. **Rationale**: an equality oracle could be vacuous; a changed proposal status must
  change the fingerprint.
