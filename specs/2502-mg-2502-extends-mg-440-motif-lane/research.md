# Research: MG-2502

- R1 Where "derived" comes from. Decision: compare stored definitions with the MG-440 relation rule. Rationale: stored lineage never names a source (`src/mgl/compiler.cpp:346` writes `mgl theme NAME IDENTITY`; no generator writes a source). Alternative: write the source into the lineage at MGL compile (rejected: changes stored compile outputs).
- R2 Route. Decision: optional input on `evaluate.diagnose`. Rationale: the AC names the diagnose output; additive option keeps every current result byte-identical. Alternative: a new tool (rejected: one more catalogue entry for one block).
- R3 Catalogue. The stdio test hashes each tool schema (`tests/fixtures/mcp/interop/tools.catalog.txt:31`); the line is regenerated with the test's WRITE_TOOLS option and the change is named in the evidence.
- R4 CHART: the motif lane and diagnose output are not CHART inputs; no ruling needed.
