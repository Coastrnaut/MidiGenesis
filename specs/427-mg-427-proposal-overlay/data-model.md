# Data model: MG-427 Proposal overlay

- **ChangeKind**: Added | Removed | Changed.
- **ProposalEntry**: kind, noteId, before (NoteItem; Removed/Changed), after (NoteItem; Added/Changed), locked
  (before.locked or after.locked), trackOrder (song order of the shown track, for sorting).
- **ProposalDiff**: baseFingerprint (uint64), candidateFingerprint, entries (FR-009 order), added/removed/changed/locked
  counts, tracks touched; immutable once computed.
- **Preview state (widget)**: optional ProposalDiff + lines, notice text. Transitions: none -> shown (set) -> none
  (clear, or scene with a different fingerprint, which sets the notice); a scene with the same fingerprint keeps it.
