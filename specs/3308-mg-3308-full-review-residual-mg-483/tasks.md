# Tasks: What importers do with a stored provider profile reference (MG-3308)

**Input**: spec.md, plan.md, research.md, contracts/checks.md

## Phase 1: Setup

- [x] T001 Create `tests/core_standalone/provider_reference_import_check.cpp` with modes `matrix` and `resolve` (MG_TEST_MAIN_ARGS) and register `core.provider_reference_import_matrix` / `_resolve` in `tests/privacy_provider.cmake` (PASS `provider_reference_import_check: OK <mode>`, TIMEOUT 300)

## Phase 2: User Story 1 - reader matrix (P1)

- [x] T002 [US1] In `tests/core_standalone/provider_reference_import_check.cpp` build the 7 inputs (valid, unknown id, tampered id, `api_key` field, key-like model text, numeric kind, extra key) on a made-up `https://models.example.invalid` provider and wrap each for the list, choice and draft readers
- [x] T003 [US1] Assert the 21 outcomes of research R2; accepted ids byte-identical; no refusal message contains the secret-like value; print one `cell` line each
- [x] T004 [US1] Edge cases: a list with one bad member refused whole; a draft with no provider object gives `composer.quickstart.field`

## Phase 3: User Story 2 - no substitution (P1)

- [x] T005 [US2] `resolve` mode: the oracle over a resolver function; registry with the profile gives the same id; registry with only another same-kind profile gives `composer.provider.missing` naming kind, origin and model; `resolveReferences` agrees; offline built-in resolves
- [x] T006 [US2] Planted resolver matching by kind is caught by the same oracle (`planted caught: kind match`)

## Phase 4: User Story 3 - archive round trip (P2)

- [x] T007 [US3] Create `tests/core/r6_archive/provider_reference_archive_check.cpp`: SQLite store, `storeNewSongDrafts`, `exportArchive`, `importArchiveAsNewWorkspace`, compare the provider choice text byte for byte, resolve missing on an empty registry, archive holds no key-like text
- [x] T008 [US3] Register it in `tests/core/CMakeLists.txt` beside archive_check_check as `core.provider_reference_archive_roundtrip` (mg_qt_tests, offscreen ENV, TIMEOUT 300)

## Phase 5: Polish

- [x] T009 Add dropped-list rows if the core filter drops the new tests (`tests/governance/gate_core_step/core-step-dropped-tests.tsv`), build through the token, run quickstart regex plus `^governance\.(interface_index|r6_test_honesty)$`, record results in plan.md

## Dependencies

T001 -> T002..T006; T007 -> T008; T009 last. US3 is independent of US1/US2.
