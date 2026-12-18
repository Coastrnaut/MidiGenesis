# Research: MG-3586

- Committed blobs: the new fixture is f4dac7d8... (manifest pin), the fixture at 3c7357583 is 23440ee8... (superseded hash).
- `git diff 3c7357583 3d9cdfea9` of the fixture: only the column name, one 0.0 per piece's values (6), the new
  per-level list in `result.song.repetition` (6 zeros), `metric_registry_size` 132 to 133 and
  `relation_declarations_sha256` dbace90d to 28294001. `content_hash` and every other value are unchanged.
- Decision: compare as JSON data after undoing those changes (`string(JSON EQUAL)`, CMake 3.19+). Rationale: exact,
  no tolerance, no recomputation. Alternative: a text diff (rejected: depends on formatting and line endings).
- Decision: a fixed old commit (clarification). Alternative: search the history (rejected: a later rewrite could match).
