# Research: MG-1970

- Decision: refuse at commit, warn on read. Rationale: docs/mgl/grammar/versioning.md classes "limit added" as breaking;
  keeping the parser unchanged keeps every old file loading. Alternative rejected: a grammar revision with a migration
  that strips code points (changes old songs' titles and hashes).
- Decision: exact upper-case keywords. Rationale: `kKeywords` holds words such as KEY, NOTE, RHYTHM, ENERGY, DENSITY that
  are common lower-case track names in AI plans. Alternative rejected: case-blind (refuses ordinary names).
- Decision: parent comparison. Rationale: an old song with a legacy name must stay editable (spec US1-3, US2-3).
- Store paths: `ws::compilePlan` is the single plan commit path (11 callers in src/). Composition-level renames of
  tracks in the studio are not plan entries and are out of scope (no MGL name is stored there).
- Existing escapes: `sanitizeText` (MG-166) escapes bidi controls in diagnostics; this feature reuses it for messages.
