# Research: MG-2887

## R1 Where to keep the draft link
- Decision: in the approval's commit record (the MG-378 attribution record), optional key `draft_source`.
- Rationale: same transaction as the version; read by every front end through `revisionMetadata`.
- Alternatives: a merge parent (changes the graph and undo semantics; rejected); the decision record of MG-338 (not every approval has one).

## R2 Edited flag
- Decision: derived on read from the stored draft hash and the approval's result hash; not stored.
- Rationale: one source of truth; nothing to disagree with.

## R3 Draft branch deleted later
- Decision: the stored hash keeps the attribution readable; when the draft still exists the hash is cross-checked.
