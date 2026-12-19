# Research: Cleanup space report keeps reuse fragments (MG-1516)

## Space

- Decision: std::filesystem::space(workspace).available after the deletions.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Free space (includes blocks reserved for the administrator).

## Recorded files

- Decision: The `files[].path` entries of every event in events.jsonl that start with `fragments/`.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: checkRecord problems only (would not name the files).

## Safety

- Decision: Read the reuse list and the record first; refuse on any read error before deleting; never follow sub-folders.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Best-effort deletion with errors at the end.
