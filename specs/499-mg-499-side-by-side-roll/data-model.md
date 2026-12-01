# Data model: MG-499 Side-by-side roll

View state only; nothing is stored.

- **Synchronized viewport**: `scrollX`, `scrollY`, `zoom` (num/den), `rowHeight` copied from the moved roll; `width`
  and `height` stay per roll.
- **MappedSelection**: `ids` (selected IDs present on the other side, unique, input order), `withoutMatch` (selected IDs
  absent on the other side).
- **ReadOnlyEditSink**: `refused()` count; every submit returns `pianoroll.read_only` with the read-only message.
- **Promotion request**: the candidate record hash, emitted only after confirmation.
