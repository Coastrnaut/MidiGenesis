# Data model: MG-2472

- MissingContextItem {kind "unmapped_cadence", bar (1-based), section (label or "")}.
- ConstraintResolution {chosen: [IntentConstraint], superseded: [{constraint, replacedBy}], conflicts: [{earlier, later}]}.
- RejectedRound {round, finding, patchHash, reason}.
- ReopenedRound {transaction, baseToken}.
- RoundStatus {round, status kept|unheard}.
- FalseEdit {noteId, track, pitchBefore, pitchAfter (-1 removed)}.
