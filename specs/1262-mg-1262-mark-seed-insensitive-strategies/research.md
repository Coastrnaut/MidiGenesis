# Research: MG-1262

- Decision: `GeneratorRegistry::run` with the default substream-by-id, seeds 1 and 2, compared by catalog fingerprint.
  Rationale: the same path the lab and describe use, so the measurement matches what a user gets. Alternative: compare
  MG-253 semantic descriptors (would call "nearly the same" insensitive; rejected, the AC asks whether the output
  ignores the seed).
- Decision: the routine lives in the catalog layer (`math.h`/`catalog.cpp`), not in the lab. Rationale: the CLI and the
  lab both need it. Alternative: lab-only (CLI would duplicate it).
- Decision: MCP `generator.describe` unchanged. Rationale: its output schema hash is pinned in
  `tests/fixtures/mcp/interop/tools.catalog.txt`; a schema change is its own follow-up.
