# Data model: MG-158 MGL decompiler

- **DecompileResult**: `document` (optional MGL Document), `diagnostics` (warnings/notes with counts in the message and the first
  score path), `trackNames` (score track index → plan track name), `sectionNames` (score section index → plan section name).
- **RoundtripProjection**: `ppq`, `tempos` [(tick, micros)], `meters` [(bar, num, den)], `key` (tonic, scale), `sections`
  [(start bar, bars, type, energy, tension)], `chords` per bar piece [(start, duration, symbol, root, sorted pitch classes, bass)],
  `tracks` [(role, channel, program, notes [(start, duration, pitch, velocity, articulation)] sorted, controls [(tick, type, a, b)] sorted)].
  Names are compared separately via the rename maps. Equality = supported-event roundtrip.
