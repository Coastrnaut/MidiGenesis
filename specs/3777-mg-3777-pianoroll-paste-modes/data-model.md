# Data model: MG-3777

- **PasteMode**: Merge | Replace | Insert; names "merge", "replace", "insert".
- **NoteEdit (PasteReplace)**: targets = notes removed (may be empty), creations = pasted notes, scopeToken.
- **NoteEdit (PasteInsert)**: targets = notes moved, deltaTick = span length (> 0), creations = pasted notes.
- **Span**: target tracks (those receiving creations) x [barToTick(bar), barToTick(bar + lastBar - firstBar + 1)).
