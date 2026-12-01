# Research: MG-443 Region locks

## R1 Locks prevent content changes, not visibility; shown with icons; undoable (S621)

- **Decision**: A region lock refuses any change to protected material (add, delete, move, resize, alter); it never hides or mutes; the panel shows a lock glyph and text, not colour alone; adding/removing a lock is one undo step.
- **Rationale**: Studio Pro's track lock blocks adding, deleting, recording and pasting events and arranger moves while mute/solo/rename stay allowed; event locks are shown with icons; locking is recorded in undo history (S621).
- **Alternatives**: Separate time-lock and edit-lock kinds per region. Deferred: the kinds here are material kinds (notes, controllers, chords); one strict lock meets the acceptance gate.

## R2 One shared check

- **Decision**: Extend `orch::lockViolations` / `lockSummaryOf`, the check every versioned change and every AI path already uses.
- **Rationale**: Round 3 rule "locks, scope and stale revision checks precede every mutation" through one authority; a second checker could diverge.
- **Alternatives**: A region check only in the workspace service. Rejected: the workbench, composer session and arrangement previews call the orchestration check directly.

## R3 Storage in the song

- **Decision**: Metadata key `locks.regions`, written only when non-empty.
- **Rationale**: Saved, versioned, restored and archived with the song with no schema migration; existing bytes and hashes unchanged.
- **Alternatives**: New workspace table. Rejected: locks must travel with each version (restore restores locks) and with .mgproj.
