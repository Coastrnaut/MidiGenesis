# Research: MG-2213

## R1 Where to ask
- Decision: in `StudioDocument::apply`, the studio's one edit path, through an optional hook installed by the main window.
- Rationale: covers the harmony lane key change, section edits and any later tempo editor (FR-007); tests can install a scripted answer.
- Alternatives: per-panel dialogs (misses routes); a refusal in the workspace service (would change agent and CLI behaviour, rejected).

## R2 What "affected" means
- Decision: the MG-3558 timing rule (tempo, metre or key in force at the lock start and every change point inside the lock).
- Rationale: one rule for "heard as before" across the product; a change before the lock that still holds counts.

## R3 Locked tracks
- Decision: a locked track's range is its first note start to its last note end; a track with no notes is not listed.
- Rationale: a tempo change after the track's last note does not change how it sounds.

## R4 Undo, redo, restore
- Decision: not asked (they go through undo()/redo(), not apply()).
