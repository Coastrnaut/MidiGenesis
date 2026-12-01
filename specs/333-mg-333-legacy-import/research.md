# Research: MG-333 Legacy import

## R1 - Oracle for "roundtrip score hashes"

- **Decision**: The legacy reader of the same file is the oracle; equality of the workspace score content hash
  (`mgblob1 score` header + canonical JSON, MG-320) with the hash of the legacy-read score.
- **Rationale**: Independent of the import code path; any normalization the importer adds would show up.
- **Alternatives**: Compare note lists (rejected: misses metadata and stable IDs).

## R2 - Unsupported fields

- **Decision**: Structural diff of the parsed project body against the reserialized legacy-loaded score: every JSON
  object key present in the source but absent after the load round trip is reported by JSON Pointer path (S592,
  RFC 6901 syntax). MIDI: the importer's own counters and warning codes. MGL: compile warnings.
- **Rationale**: Reports what is actually lost, not a hand-maintained list that could drift.
- **Alternatives**: Static schema list (rejected: drifts).

## R3 - Journal semantics

- **Decision**: Last complete `MGJ1` record (torn tail ignored, existing reader); with a project it becomes the
  draft branch `recovered-journal` forked from the initial empty version, never merged automatically.
- **Rationale**: Journal content may be newer than the project but was never saved by the person; autocreator.md
  section 5 forbids silent replacement and history rewriting.

## R4 - Cleanup on refusal

- **Decision**: Read and validate all sources before touching the target; remove only what this import created.

## Sources

S592 RFC 6901 JSON Pointer (path notation of dropped fields). Note: docs/round3/research/mg-333-legacy-import.md.
