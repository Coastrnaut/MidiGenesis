# Data model: MG-152

- **HarmonyStmt** (extended): `name`, `bars`, `voicing?` (close|open|drop2|drop3|spread), `cadences[]` {type, bar?}, `modulations[]` {key {tonic, mode}, bar}, `locks[]` {from, to}. Bars hold chord symbols or roman numerals.
- **ChordSpan**: `start`, `end` (ticks), `bar` (MGL bar), `harmonyBar` (1-based expanded index), `harmony` (name), `text` (as written), `roman` (bool), `root`, `quality`, `bass`, `pitchClasses`, `symbol` (spelled), `key` (KeySpec in force), `locked`, `voicing` (MIDI pitches, ascending).
- **HarmonyRealization**: `spans` (ordered by start), `diagnostics`, `ok()`.
- Validation rules: lock range 1 ≤ from ≤ to ≤ expanded length; modulation bar 1..length, unique per bar; cadence bar 1..length; see plan Design Notes.
