# Research: MG-252 Catalog integration

No new literature is needed: the feature integrates and validates existing registrations. Each strategy's
method provenance is already recorded in its metadata and in `docs/research/sources.json` by MG-222..MG-249; this
feature checks that the provenance field is present, it does not add claims.

## Decisions

- **Where the validator lives** — Decision: metadata/vocabulary/count validation in `src/generators` (pure
  function over a registry); fixture runs, MGL compile and genre-profile checks in `catalog_tool`. Rationale: the
  module direction is mgl -> generators; a generators function calling mgl would invert it. Alternatives: a new
  QtTest (rejected: would not run in the core-only preset); a check inside `src/mgl` (rejected: out of scope).
- **Id/parameter patterns** — Decision: reuse the MCP schema patterns `^[a-z][a-z0-9_]{0,63}$` and
  `^[a-z][a-z0-9_]{0,31}$` (src/mcp/generator_tools.cpp) as the integration contract. Rationale: an id that fails
  them is unreachable through MCP. Implemented with character loops, not std::regex (determinism, speed).
- **Category vocabulary** — Decision: closed list of the 36 categories in use. Alternative: open vocabulary with a
  minimum count per category (rejected: does not catch typos such as `voiceleading`).
- **CLI reachability** — Decision: `midigenesis catalog <id>` prints the fixture fingerprint; a CMake script
  compares it for every id with the committed fixtures. Alternative: a hidden `--check-all` flag (rejected: would
  test the CLI with itself).
- **Compose with strategy selection** — Decision: `generate --strategy ROLE=ID[,ROLE=ID]` populating the existing
  `ComposeRequest::strategyOverride`. Rationale: reuses the path the MGL compiler and AI planner already use.
- **MCP** — Decision: no change; `core.mcp_standalone` (MG-187) already runs `generator.run` for every registered
  id. The integration report records this coverage by reference.
- **Studio** — Decision: no change; the studio only displays the registry size (`ModelManager::engineCount`).
