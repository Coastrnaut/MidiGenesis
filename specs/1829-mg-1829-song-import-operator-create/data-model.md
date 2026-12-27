# Data model: MG-1829

- **LegacyFormat::ScoreJson** (name `score`): source format of a score JSON file. Detected when the top-level object's `schema` equals
  `midigenesis.composition`; read with `schemaVersion` 1 (current) or 0 (migrated). Not stored; `migration.from_format` prints `score`.
- **LegacyRead** for ScoreJson: `sourceSha256` of the bytes, `sourceVersion` "schemaVersion N", `title` (score title, else stem), `scoreHash` from
  `finish`, `dropped` empty, `warnings` empty.
