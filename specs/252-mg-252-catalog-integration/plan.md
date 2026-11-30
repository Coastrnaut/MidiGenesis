# Implementation Plan: MG-252 Catalog integration

**Branch**: `worktree-agent-ac4a3719acb52cdd6` (spec dir `252-mg-252-catalog-integration`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free catalog integration validator to `mg_core` (`mg::gen::validateCatalogMetadata`, closed category
vocabulary, `kCatalogStrategyTarget = 250`), extend the existing developer tool `catalog_tool` with
`integration-check` / `integration-report` / `integration-selftest` subcommands that additionally run every strategy
on the fixture twice, compare with the committed fixtures, compile a one-track MGL document per strategy and check
genre-profile strategy references, and write `docs/catalog/integration.md`. Close the CLI gap: `midigenesis catalog
<id>` (describe + fixture fingerprint) and `midigenesis generate --strategy ROLE=ID[,ROLE=ID]`. CTest: in-process check
and negative self-test in every preset; a CMake-script loop drives the CLI for every id; per-role CLI compose tests.
No strategy, fixture hash or baseline changes.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `mg_core` (`GeneratorRegistry`, `catalogFixtureInput`, `catalogFingerprint`, `genreProfiles`, `mgl::parseText`, `mgl::validateSemantics`, `mgl::compile`), `Json`
**Storage**: reads `docs/catalog/fixtures.json`; writes/compares `docs/catalog/integration.md`
**Testing**: CTest `catalog.integration`, `catalog.integration_negative`, `catalog.cli_reachability`, `cli.generate_strategy*`, `cli.catalog_describe*`; existing `test_catalog`, `benchmark.*`, `core.mcp_standalone` unchanged
**Target Platform**: Windows 11 x64 (Debug, Release, core-only Debug)
**Performance Goals**: in-process check < 120 s Release / < 300 s Debug (TIMEOUT 600); CLI loop < 300 s
**Constraints**: no edits to src/mcp, src/mgl, src/qt, src/ai, src/orchestration, src/evolution; no strategy added/removed; fixture hashes frozen
**Scale/Scope**: 292 strategies, 36 categories, 52 genre profiles

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows, Qt-free core | validator in `src/generators`, tool links `mg_core` only | PASS |
| II Deterministic, offline | reads committed files only; double-run determinism check | PASS |
| III Modular | generators validator does not depend on mgl; MGL reachability lives in the tool (mgl -> generators direction preserved) | PASS |
| V Test-first | red build log recorded before the validator header exists | PASS (planned) |
| VI Honest claims | report states counts measured by the tool; no quality claims | PASS |
| VII Provenance | no new sources; provenance completeness is checked, not asserted | PASS |
| Historical gates | 118 baseline and 292 fixtures unchanged; `cli.catalog` "292 strategies" unchanged | PASS |

Post-design re-check: PASS.

## Design

- `include/midigenesis/generators/catalog_integration.h`, `src/generators/catalog_integration.cpp`:
  - `inline constexpr std::size_t kCatalogStrategyTarget = 250;`
  - `const std::vector<std::string>& catalogCategoryVocabulary();` (36 names, sorted)
  - `struct CatalogGap { std::string id; std::string kind; std::string detail; };` kinds: `metadata`, `vocabulary`, `parameter`, `count`, `duplicate`
  - `std::vector<CatalogGap> validateCatalogMetadata(const GeneratorRegistry&, std::size_t target = kCatalogStrategyTarget);` (FR-001, FR-003 count)
  - `bool isCatalogId(const std::string&)`, `bool isCatalogParamName(const std::string&)` (MCP patterns, without std::regex)
- `tests/tools/catalog_tool.cpp` (existing tool; legacy `catalog_tool <dir>` unchanged):
  - `integration-check <root>`: validator + run/determinism/validity/fixture match + unique fingerprints + MGL semantic + MGL compile + genre-profile references; writes report to a temp string, compares with `docs/catalog/integration.md` ignoring CR; prints `catalog integration: N strategies (target 250), 0 gaps` and exits 0 only with zero gaps and a fresh report.
  - `integration-report <root>`: same, writes the report.
  - `integration-selftest`: builds synthetic registries with one defect each (short registry, empty provenance, unknown category, default outside range, bad id, duplicate role, bad param name) and requires each to be detected; also a deterministic-violation strategy (output depends on a global counter) caught by the run check.
- `src/cli/main.cpp`: `cmdCatalog(args)`: no positional -> unchanged list; `<id>` -> metadata lines + `fixture_sha256=<hex>` + `notes=<n>`; unknown id -> exit 5. `requestFrom`: `--strategy ROLE=ID[,ROLE=ID]` parsed into `strategyOverride` (after preset handling); unknown role/id -> `cli.strategy` validation error (exit 5). Usage text updated.
- `tests/cli/catalog_reachability.cmake`: runs `midigenesis catalog`, extracts ids, runs `midigenesis catalog <id>` for each, compares fingerprint with `docs/catalog/fixtures.json` (`string(JSON ...)`), fails on mismatch or missing; prints `catalog_reachability: N ids ok`.
- `tests/CMakeLists.txt`: register the tests; generate tests per role with `--strategy`.
- `docs/catalog/integration.md`: generated report; `docs/catalog/README` note not needed (strategies.md header references it via catalog_tool? No: strategies.md is unchanged to keep its generator stable).

## Oracles

- Metadata rules are restated independently in the self-test fixtures (each defect constructed by hand).
- Fixture match: committed `fixtures.json` (golden master) vs fresh runs; baseline 118 via existing `test_catalog`/`baseline` tests.
- CLI reachability: CMake JSON parser reads the committed fixtures independently of the C++ code.
- MGL path: compile output must contain a track whose `engine` equals the id with at least one note.

## Gap handling

Gaps found are fixed with minimal metadata/registration changes and recorded in `docs/catalog/integration.md`
("Gaps found and fixed"). Changing a strategy's output is out of scope; if unavoidable it would be a version bump,
documented explicitly.
