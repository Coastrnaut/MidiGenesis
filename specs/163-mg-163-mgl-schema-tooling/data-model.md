# Data model: MG-163 MGL schema tooling

- **Schema pin**: `kMglSchemaId = "urn:midigenesis:mgl:1"`, `kMglSchemaRevision = 1`, `kMglSchemaSha256` (64 lowercase hex) of
  `mglSchemaText()` = `mglJsonSchema().dump(2) + "\n"` (sorted keys, LF).
- **Schema `$defs`**: identifier, enumWord, pitch, pitchClass, chordOrNumeral, duration, beat, position, key, tempo, meter,
  section, harmonyBar (recursive: chord array or group `{repeat, bars}`), cadence, modulation, lock, harmony, transform,
  intervals, theme, phraseItem (oneOf ref-form / rest-form), phrase, follow, register, params, override, track, patchOp, patch.
  Root: closed object, required `mgl_version` (const 1).
- **Schema validation diagnostic**: `mgl.jsonschema.type | required | additional | enum | const | pattern | min_items |
  length | range | one_of | unsupported` with JSON-pointer `path`.
- **ModelExample**: `{id (identifier), purpose (one line), text (canonical MGL text)}`; at least 8.
- **Model reference**: Markdown: title, schema id/revision/hash, rules (≤ 25 lines), each example as a fenced `mgl` block;
  pinned `kModelReferenceSha256`.
