# Data model: MG-1576

- **UndoScope**: tracks (stable ids, at least one), bars (optional pair first,last; 1-based inclusive, first<=last).
- **ScopedUndoResult**: song (Composition), restored (notes put back or reverted), removed (notes the step created),
  settingsRestored (track count), label.
- **Conflict**: error `pianoroll.undo_conflict` whose message lists up to 20 items "<track> bar <B> pitch <P>" or
  "<track> settings", then a count.
