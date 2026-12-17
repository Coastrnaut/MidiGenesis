# Implementation Plan: MG-3611 · F04 Registration census

**Branch**: `speckit/f-catalogue-a` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3611-mg-3611-mgchart-registration-census/spec.md`

**Note**: retrospective plan of the work on feat/f04-f09-catalogue (64b5cfb92, 8a1131339), gated in batch gate
20261217T051341Z at source 4e3baefae.

## Summary

One Qt-free native function compares the committed historical ID list with the live registry and returns added,
removed, duplicate and disabled lists; a test-program command prints it with class counts and policy-name checks and
passes only on a one-to-one reconciliation. A second command writes the per-ID working table outside the repository.
The same census runs over a metadata snapshot so planted defects can be tested without changing the registry.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows; GCC/Clang and Apple Clang in CI)

**Primary Dependencies**: mg_core only (generator registry, performance_edit adapter tables, core Json)

**Storage**: reads tests/catalog/fixtures.json; writes nothing in the repository (census report goes to a caller path)

**Testing**: CTest `catalog.f04_census` (census-check on the live registry) and `catalog.f10_metadata_negative`
(metadata-selftest, which includes the planted census cases)

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: library function plus test-program commands

**Performance Goals**: the census check finishes well inside its 120 s timeout (0.04 s in the gate)

**Constraints**: Qt-free (mg_core); read only; generator outputs and fixture hashes unchanged

**Scale/Scope**: 292 historical IDs, 292 registrations, 11 policy selectors, 3 policy actions

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| II. Offline deterministic core | Qt-free, no I/O in the library function; deterministic sorted output | Pass |
| III. Modular engines | Lives in src/generators beside the registry; the tool is a test program | Pass |
| V. Proportionate verification | One product check plus planted self-test cases; run in the batch gate | Pass |
| VI. No unsupported claims | Counts printed from the live registry, not asserted by hand | Pass |
| Scope: at least 250 strategies | Census confirms 292 registered | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3611-mg-3611-mgchart-registration-census/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/census-commands.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/catalog_metadata.h   CatalogCensus, censusAgainst, censusOfSnapshot, catalogClass
src/generators/catalog_metadata.cpp                 census(), class derivation, snapshot builder (shared with MG-3617)
include/midigenesis/generators/performance_edit.h   policySelectorIds, policyActionIds (read)
tests/tools/catalog_metadata_tool.cpp               census-check, census-report, metadata-selftest
tests/catalog/CMakeLists.txt                        catalog.f04_census, catalog.f10_metadata_negative
tests/catalog/fixtures.json                         historical ID list (read only)
tests/catalog/metadata.json                         committed per-ID snapshot (MG-3617)
```

**Structure Decision**: the census shares the metadata authority with MG-3617 so there is one native description of
the catalogue.

## Complexity Tracking

No violations.
