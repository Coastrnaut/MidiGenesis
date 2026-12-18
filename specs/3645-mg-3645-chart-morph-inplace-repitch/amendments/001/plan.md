# Implementation Plan: MG-3645 amendment 001 · catalogue migration rows and a fixed-baseline metadata check

**Branch**: `feat/mg-3645-migrations-3695` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The plan adds a fixed baseline snapshot and 31 migration rows. It then extends the test-only metadata tool in three
ways:

- The check compares the baseline with the committed snapshot as well, using the existing `compareCatalogMetadata`,
  and verifies `from` and `to` on every class row.
- metadata-write refuses to write a snapshot with breaking changes that have no row.
- The selftest plants a change hidden by regeneration.

No product code changes.

## Technical Context

- **Language**: C++20, in the test tool `mg_core_tests catalog_metadata_tool` (tests/tools/catalog_metadata_tool.cpp).
- **Data**: tests/catalog/metadata-baseline.json (new; `git show 3dfe8f526:tests/catalog/metadata.json`, byte for byte)
  and tests/catalog/metadata-migrations.json (31 rows).
- **Tests**: catalog.f10_metadata (metadata-check, whose PASS regex is unchanged) and catalog.f10_metadata_negative
  (metadata-selftest).
- **Constraints**: mg_core is untouched and stays Qt-free. No network.

## Constitution Check

| Principle | How the plan meets it |
|-----------|-----------------------|
| I. Native toolchains | C++ and CMake only. No new tool. |
| II. Offline core | No product change. The tool reads repository files only. |
| V. Proportionate verification | The existing check is extended, with planted selftest cases and a recorded manual removal. |
| VII. Provenance | Each row names the commit that introduced its change. The baseline is a verbatim historical file. |

Gate result: PASS before and after design.

## Project Structure

```
specs/3645-mg-3645-chart-morph-inplace-repitch/amendments/001/  spec, plan, research, data-model, contracts, quickstart, tasks
tests/tools/catalog_metadata_tool.cpp     check, write, selftest
tests/catalog/metadata-baseline.json      new, fixed
tests/catalog/metadata-migrations.json    31 rows
```

## Complexity Tracking

None.
