# Data model: MG-153

- **ThemeStmt** (extended): `intervals?` {`start` pitch, `steps` [int | rest] ≥1}, `transforms[]` (MotifTransform).
- **MotifTransform**: `op` (transpose|invert|retrograde|augment|diminish|fragment), `semitones?` int, `axis?` pitch, `factor?` positive rational, `from?`/`to?` int.
- **PhraseStmt**: `name` id, `items[]` ≥1 of PhraseItem.
- **PhraseItem**: `ref?` id with `transforms[]`, or `rest?` duration (exactly one of ref/rest).
- **MotifNote**: `pitch?` (MIDI 0..127; absent = rest), `length` (Rational > 0, whole notes).
- **ResolvedMotif**: `name`, `notes`, `identity` (`mot1-` + 16 hex), `lineage` (e.g. `MAIN`, `invert(D5)`, `retrograde`).
- **Recurrence**: `ref`, `sourceIdentity`, `identity`, `offset` (Rational), `item` index, `depth`.
- **ResolvedPhrase**: `name`, `notes`, `identity`, `recurrences`.
