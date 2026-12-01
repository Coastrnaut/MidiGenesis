# Research: MG-376 Session integration gate

No new source; reused S744 (event sourcing: rebuild state from the durable record; replay must not resend external
messages), S743 (single writer), S556 (idempotency keys: a retried request needs an explicit decision) and S520
(optimistic offline lock: stale writes refused). Note: `docs/round3/research/mg-376-session-integration-gate.md`.

## Decision 1: gate on durable records only

- Decision: compare a canonical fingerprint of the durable session (ids, states, assignments, decisions, branch content
  hashes) before and after a crash, and a census of request attempts before and after every resume step.
- Rationale: S744 - state is rebuilt from the record; equality of the record is the strongest observable check; the
  census proves that reopening and resuming sent nothing (autocreator section 5: no automatic network on reopen).
- Alternatives: compare in-memory objects (rejected: not what survives a crash).

## Decision 2: crash = dropping every service without a shutdown step

- Decision: the scenario drops store and services mid-work (no MG-345 graceful shutdown); SQLite run reopens the file.
- Rationale: the process-kill matrix exists (MG-339/MG-346); this gate covers the orchestration layer above it.
