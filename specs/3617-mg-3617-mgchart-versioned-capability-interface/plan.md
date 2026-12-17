# Implementation Plan: MG-3617 · F10 Versioned capability interface

**Branch**: `speckit/f-catalogue-b` (built on `feat/f04-f09-catalogue`) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: the gated spec.md (unchanged; corrections would go to amendments/)

## Summary

`catalogMetadata()` in src/generators/catalog_metadata.cpp is the one Qt-free authority: it derives the versioned
description of every registered strategy from the live registry, the audited unit table (MG-3615) and the
existing-part adapter tables. tests/catalog/metadata.json is its committed snapshot; `compareCatalogMetadata()` reports
breaking changes unless tests/catalog/metadata-migrations.json declares them. `catalog_metadata_tool` drives
catalog.f10_metadata (freshness, compatibility, units) and catalog.f10_metadata_negative (planted cases).
`midigenesis catalog --metadata` prints the same document; docs/cli/README.md and docs/mcp/README.md describe it.
Built and gated in 20261217T051341Z. Remaining: FR-6 has no automated check that the CLI view equals the snapshot; a
CLI test is added (cli.catalog_metadata).

## Technical Context

**Language/Version**: C++20, Qt-free mg_core; CMake script test
**Primary Dependencies**: generator registry, performance editor tables, core JSON
**Storage**: tests/catalog/metadata.json (canonical JSON), tests/catalog/metadata-migrations.json
**Testing**: CTest catalog.f10_metadata, catalog.f10_metadata_negative, catalog.f04_census, new cli.catalog_metadata
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: native library + CLI
**Performance Goals**: each test under its 120 s timeout
**Constraints**: existing outputs (catalog listing, chart-morph --catalog, MCP tools, fixture hashes) unchanged
**Scale/Scope**: 292 entries, 177 parameters

## Constitution Check

| Principle | Verdict |
|---|---|
| I Native toolchains | Pass: C++ and a CMake script test. |
| II Offline, deterministic core | Pass: Qt-free, no I/O in the authority; canonical JSON. |
| III Modular engines | Pass: read-only view over the registry. |
| IV Verified MIDI correctness | Pass: no generator change. |
| V Proportionate verification | Pass: freshness, compatibility and a planted-defect self-test; one CLI equality test. |
| VI Honest quality | Pass: describes capabilities only. |
| VII Provenance and privacy | Pass: no private data. |

Post-design re-check: unchanged.

## Project Structure

```text
include/midigenesis/generators/catalog_metadata.h   schema constants, catalogMetadata, census, compareCatalogMetadata
src/generators/catalog_metadata.cpp                 the authority
src/generators/catalog_units.inc                    audited units (MG-3615)
tests/tools/catalog_metadata_tool.cpp               census-check, metadata-write, metadata-check, metadata-selftest
tests/catalog/metadata.json, metadata-migrations.json
tests/catalog/CMakeLists.txt                        catalog.f04_census, catalog.f10_metadata(_negative)
src/cli/main.cpp                                    catalog --metadata
tests/cli/catalog_metadata.cmake (new)              CLI view equals the committed snapshot (LF-normalised)
tests/cli/CMakeLists.txt                            cli.catalog_metadata (new)
docs/cli/README.md, docs/mcp/README.md              references
```

**Structure Decision**: keep the authority in mg_core; the CLI and tests only print or compare it.

## Complexity Tracking

None.
