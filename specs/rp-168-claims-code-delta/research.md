# Research: RP-168

- Decision: evidence is source at origin/main fc24fa1b read with `git show`/`git grep`.
  Rationale: the main checkout holds an uncommitted staged merge (e.g. `src/cli/adherence_cli.cpp`), so its Release
  binaries (built 20:33) do not match origin/main. Alternatives: running binaries (rejected as evidence).
- Decision: counts (metrics, constructs, roles) are counted from source tables (`metricCatalog()` entries, song
  descriptors, `runnable()` list) and docs count markers. Rationale: no build allowed. Alternative: `metrics_catalog` MCP
  tool (server build unknown; rejected).
- Decision: severity scale paper-relevant > user-visible > cosmetic, as defined in the spec.
- Decision: the search areas are scanned by targeted grep for strong-claim words (never, only, always, byte-identical,
  at most, counts) and by reading the strings around them.
