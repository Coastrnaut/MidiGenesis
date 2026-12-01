# Data model: MG-401

- **PaletteEntry**: id (action object name), label (menu text without "&" and "..."), menuPath ("Edit > Undo"),
  keyPath (MG-527 keyboard path), aliases (from the alias table by id), available (enabled and visible now), reason
  (empty when available), order (menu order).
- **PaletteMatch**: entry index, score (0 = no match), field (label | alias | menu | letters).
- **Alias table**: command id -> lowercase terms; at least 30 terms; every key a known window command id.
- Built at open time; never stored.
