# Contract: song content and key rows (MG-3782)

- `shell::songHasContent(song)`: true when any track has a note or `song.chords` is not empty.
- `shell::keyRows(song)`: rows as in data-model.md.
- `shell::keyRowText(row)`:
  - defined: `<span>: declared <D>, estimated <E>` + (` - MISMATCH` when flagged); keys as `analysis::adherenceKeyText`
    ("D minor").
  - undefined: `<span>: declared <D>, estimated undefined (no pitched note)` or
    `... estimated undefined (flat pitch-class distribution)`.
  - section spans read `Section <label> (bars a-b)` (1-based, inclusive); the song row reads `Song`.
- Inspector: QLabel `inspectorKeyCheck` (accessible description "Declared and estimated key"; a label keeps its own text as its spoken name), text = the row lines joined by
  newlines, refreshed in `ContextInspectorPanel::refresh()`.
- Empty-song state (panel headers' NoNotes rule) uses `songHasContent`. The Simple page's MG-1684 emptied rule is unchanged
  (its actions need notes; it does not label the song empty).
