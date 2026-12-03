# MG-617 fixture hash record

## Kept (asserted unchanged by tests)
- Corpus MIDI pins in tests/fixtures/mgl/corpus/corpus.json (test_mgl_corpus, after merging MG-616's re-pin) - unchanged:
  no corpus plan uses the new override form, and compile output of plans without it is unchanged.
- Compiler reference MIDI digest in tests/fixtures/mgl/compile/oracle.json (test_mgl_compiler referenceDigest) - unchanged.
- Frozen metric baseline tests/fixtures/metrics/baseline_v1.txt (core.metric_baseline) - unchanged: every baseline
  fixture has at most one Lead-role track or no theme-tagged non-lead tracks, so the whole-song line equals the old line.
- core.melody_guards and core.mgl_lint expectations (MG-622, MG-619) - unchanged, tests pass.

## Changed (explicitly, with reason)
- MGL JSON schema: `overrides[*].theme` added (FR-007). kMglSchemaRevision 1 -> 2; kMglSchemaSha256
  12ffb69a60918241c6e0531ffafd2a52209a25aa73989d67c3a80b1f88eed826 -> bb1dcc5194adf510c6f36638b7aa9a7e5af26f90f055d5bd114837683d465104
  (include/midigenesis/mgl/schema.h; docs/mgl/mgl-1.schema.json regenerated with `midigenesis mgl schema`).
- Model reference (docs/mgl/model-reference.md, `midigenesis mgl examples`): new override rule text and the new schema
  revision/hash. kModelReferenceSha256 581bca15aadf0076ddac4ff015c42142494d7adee5c92523cf333c6071e797c9 ->
  45b0aa17ae6bba93dce61b12814b6bca6720a5b4f4ec3d37ccc722e608404460 (include/midigenesis/mgl/examples.h). The model
  reference is also the MGL language text sent to providers (llm_song_plan) and served by MCP.
- MCP interop fixtures tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl and resources_2026-07-28.expected.jsonl:
  the two resource descriptions (hashes, "revision 2"), the schema resource title "MGL JSON schema (revision 2)" and the
  resource sizes (guide 5680 -> 5776, schema 16281 -> 16350), as written by the server (mcp.stdio_* pass).
  src/mcp/resources.cpp now prints the schema revision from kMglSchemaRevision instead of a literal "1".
- docs/mgl/coverage-matrix.md regenerated (new construct override.theme; 127 constructs; docs/mgl/README.md count).
- docs/metrics/metric-catalog.md and metric-registry.json regenerated with `metric_tool write-docs` (melody-line
  scope/formula text of the baseline melody and interval metrics).
- Not pinned anywhere, but changed by design: melody metric values (and the interval/development/expressive/form/harmonic
  metrics that share the melody line) for songs with several Lead-role tracks, or without a Lead-role track but with
  theme tracks; every melody explanation now ends with " [melody: ...]"; `analyze` JSON gains `melodySource`.
