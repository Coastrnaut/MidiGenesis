# Research: Time locks and edit locks

## Where the kind lives

- Decision: an optional `aspect` member of the existing region lock (`all` | `time` | `edit`), omitted from the JSON
  when `all`.
- Rationale: one lock model, one enforcement path (the shared check), unchanged bytes for existing songs.
- Alternatives: new kinds bits (`timing`, `content`) beside notes/controls/chords (rejected: mixes what is protected
  with how; every reader of `kinds` would need changes); a roll-only check (rejected: agents and the CLI could bypass it).

## Matching notes for an edit lock

- Decision: by stable note id across both versions, for notes sounding in the range in either version.
- Rationale: a moved note is the same note; a move out of the range must not count as a removal.

## Other paths

- Decision: the MGL compiler, selective merge and generation keep treating any lock with `kinds & notes` as a full note
  lock. They refuse more than needed, never less; documented in the contract.
