# Research: MG-2663

- Decision: the sentence lives in the core next to the finding (`semanticFindingText`), and the JSON adds `text`.
  Rationale: every front end (studio CLI, MCP, studio window) reads the same JSON. Alternative: wording in each front end
  (drift between them).
- Decision: the stock song is imported with `readLegacy` + `importLegacy` into a MemoryWorkspaceStore with a fixed clock
  and seeded ids, as `core.r6_studio_script_*` does. Rationale: identical copies for parity and dry-run replay; no SQLite or
  Qt. Alternative: real project folders (Qt build only).
- Decision: the clash is planted by a branch edit that adds a copy of an existing pitched part moved up a fifth (seven
  semitones) over a span; MG-745 then reports parallel fifths absent from main. Rationale: deterministic, independent of
  the song's own content.
- Decision: expected hashes are pinned as string constants in the test after the first deterministic run; a later change
  is a deliberate version change.
- Decision: the named script uses `$ref` base revisions (MG-697) so the lines need no ids known in advance.
