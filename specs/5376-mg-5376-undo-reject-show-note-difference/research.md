# Research: MG-5376

## R1 Which version is the base of an undo or redo
- Decision: the first parent of the version that the undo or redo wrote.
- Rationale: MG-3494 defines the difference so; the store keeps the parent of each version, also on another branch.
- Alternatives: the version named by the undone operation; rejected, it says what was undone and not what changed for the person.

## R2 Which versions belong to a rejection
- Decision: the stored record's own base and candidate.
- Rationale: main moves on after the proposal was made. Compared with today's main, the lists would hold changes that the proposal never had.
- Alternatives: main's head; rejected for this reason.

## R3 Where the answer goes when a version can't be read
- Decision: into the field, with exit code 0.
- Rationale: the rejection is the person's decision and is stored first; a damaged candidate is a reason to reject it, not a reason to refuse.
- Alternatives: refuse the command; rejected, the damaged proposal could never be turned down.
