---

description: "Task list for MG-3611 (F04 registration census), retrospective"
---

# Tasks: MG-3611 · F04 Registration census

**Input**: Design documents from `specs/3611-mg-3611-mgchart-registration-census/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/census-commands.md, quickstart.md

**Tests**: requested by the spec (SC-001, SC-003): `catalog.f04_census` and the census cases of
`catalog.f10_metadata_negative`.

## Phase 1: Setup

- [X] T001 Register the test program `catalog_metadata_tool` (mg_core_tests, linked to mg_core only) in tests/catalog/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare `CatalogCensus` (added, removed, duplicates, disabled, registered, historical; ok() = "removed empty and duplicates empty") and `censusAgainst`, `censusOfSnapshot`, `catalogClass` in include/midigenesis/generators/catalog_metadata.h
- [X] T003 Implement the census over (id, enabled) rows with sorted lists and the class rule ("profile if a performance adapter exists; else action; else selector; else other") in src/generators/catalog_metadata.cpp

## Phase 3: User Story 1 - Reconcile the historical IDs with the live registry (P1)

**Independent Test**: `catalog.f04_census` passes with "292 ids reconciled one-to-one, 0 duplicates".

- [X] T004 [US1] Read the historical IDs from tests/catalog/fixtures.json and fail with a message when it is unreadable, in tests/tools/catalog_metadata_tool.cpp
- [X] T005 [US1] Implement `census-check ROOT` printing counts, the four lists ("-" when empty) and class counts, failing on removed or duplicate IDs, in tests/tools/catalog_metadata_tool.cpp
- [X] T006 [US1] Add CTest `catalog.f04_census` with pass expression "ids reconciled one-to-one, 0 duplicates" in tests/catalog/CMakeLists.txt
- [X] T007 [US1] Add planted census cases (duplicate historical ID, duplicate registration, missing registration, addition, disabled row, registry refusing a duplicate add) to `metadata-selftest` in tests/tools/catalog_metadata_tool.cpp

## Phase 4: User Story 2 - One census row per ID with its native status (P1)

**Independent Test**: `census-report` writes 292 rows outside the repository, each with a status.

- [X] T008 [US2] Implement `census-report ROOT OUT` with one TSV row per ID in the union, status "registered | disabled | added | missing" and the data-model columns, in tests/tools/catalog_metadata_tool.cpp
- [X] T009 [US2] Keep the persistent per-ID record in the committed snapshot tests/catalog/metadata.json (one entry per registration with id, version, class, enabled, surfaces), checked by `catalog.f10_metadata`

## Phase 5: User Story 3 - Policy names always point at a registration (P2)

**Independent Test**: census-check fails and names any policy selector or action ID without a registration.

- [X] T010 [US3] Check every ID of `policySelectorIds()` and `policyActionIds()` (include/midigenesis/generators/performance_edit.h) against the registry in `census-check`, tests/tools/catalog_metadata_tool.cpp

## Phase 6: Polish and cross-cutting

- [X] T011 Keep the census Qt-free and read only: catalog_metadata.cpp includes no Qt header and writes no file; generator outputs and tests/catalog/fixtures.json unchanged
- [X] T012 Run `catalog.f04_census` and `catalog.f10_metadata_negative` in the batch gate (Release suite) and record the result

## Verification notes (2026-12-17)

Run from a copy of the gate's Release mg_core_tests.exe (batch gate 20261217T051341Z, source 4e3baefae; the branch
differs from it only in ledger and backlog files):

- `census-check`: "292 historical, 292 registered, added -, removed -, duplicates -, disabled -"; classes profile 175,
  action 3, selector 11, other 103; "292 ids reconciled one-to-one, 0 duplicates" (T004-T006, T010).
- `census-report` to a scratch folder: 292 rows, all `registered` (T008).
- `metadata-selftest`: all 25 checks passed, including the six census cases (T007).
- `metadata-check`: 292 entries, 0 problems, snapshot fresh (T009).
- No Qt include and no file write in src/generators/catalog_metadata.cpp (T011).
- Gate test-release log: catalog.f04_census and catalog.f10_metadata_negative passed (T012).

## Dependencies

T001 → T002 → T003 → US1 (T004-T007) → US2 (T008, T009) and US3 (T010) in parallel → T011, T012.

## Implementation strategy

MVP is US1 (the one-to-one reconciliation). US2 gives the per-ID rows F05 and F07 work from; US3 closes the policy
naming gap.
