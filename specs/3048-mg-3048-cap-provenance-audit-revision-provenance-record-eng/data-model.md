# Data model: MG-3048

- **PhraseLineage**: revision (shown version), token, track (number), track_name, first_bar, last_bar (1-based, both included), notes_now, steps,
  references (LicenceDeclaration list), walked (versions read), closed, open_at (version id and code when not closed).
- **LineageStep**: revision, sequence, author, author_type (user, agent, system), role, model, operation, reason, created_at, parents,
  notes_added, notes_removed.

Rules: steps ascend by sequence. Added and removed are taken against the first parent (nothing before the first version). Nothing is stored.
