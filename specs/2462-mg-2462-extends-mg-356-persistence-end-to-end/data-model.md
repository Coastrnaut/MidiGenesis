# Data Model: MG-2462

No stored change and no product type. Test-only:

- `NoteRow`: seven numbers: track id, start, duration, pitch, velocity, note id, locked (0 or 1); lists are sorted by all seven.
- `StoredNotes`: head revision id, the stored song's bytes and the name they are stored under, note rows.
- `Reopened`: ending, head sequence, content hash, note rows, undo and redo depth, queue lines.
- Queue lines: `proposal <role> <scope> pending`, `request <role> <scope> <outcome>: <choices>`, `task <role> <scope> <status>`.
