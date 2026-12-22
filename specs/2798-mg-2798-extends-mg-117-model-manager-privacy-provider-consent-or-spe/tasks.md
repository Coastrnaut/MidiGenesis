# Tasks: MG-2798 Local Qwen entry state in the Models dock (extends MG-117)

**Input**: design documents in `specs/2798-mg-2798-extends-mg-117-model-manager-privacy-provider-consent-or-spe/`
**Tests**: requested (FR-005, CTest `backlog.r8_525.ac01`).

## Phase 1: Setup

- [X] T001 Read the current ModelManager constructor in src/gui/panels.cpp and the 02e3566725 diff to fix the planted MG-117 table shape (headers `Entry, Kind, Supported, License status`, cell `blocked: ...`)

## Phase 2: Foundational

- [X] T002 In tests/gui/mg2798_models_dock_state_test.cpp write an in-memory CredentialStore (read/write/remove on a QHash, backendName "memory") and a text collector over every descendant label, button, combo item, list item, table header and cell, and tooltip

## Phase 3: User Story 1 - local Qwen reads as an approved provider (P1) MVP

**Independent test**: `backlog.r8_525.ac01` passes and prints both planted faults `caught`.

- [X] T003 [US1] Oracle `licenceBlocked(texts)`: true when a text holds "blocked" (case-insensitive) with "licen" or "qwen", or a table header equals "License status"/"Licence status"; oracle `localProviderOk(dock)`: the `providerKind` combo has an item with data `int(ProviderChoice::LocalCompatible)` whose model item is enabled
- [X] T004 [US1] Test slot `freshDockShowsNoLicenceBlock`: fresh dock on a QTemporaryDir settings.ini; assert !licenceBlocked, localProviderOk, and 0 QNetworkAccessManager children; no text offers a model download ("download" with "model" or "weights")
- [X] T005 [US1] Test slot `gateReasonNeverLicence`: llmGateReason() for no endpoint, `http://127.0.0.1:1234/v1` in offline mode, and the same in LocalOnly with model id `local-model`; none contains "licen"; the last is empty; never calls testConnection
- [X] T006 [US1] Test slot `plantedFaultsCaught`: (a) add a child QTableWidget with the MG-117 headers and row `qwen-candidate | llm | no (removed) | blocked: license not approved` -> licenceBlocked true; (b) disable the LocalCompatible combo item -> localProviderOk false; print `planted fault (...): caught`
- [X] T007 [US1] Register `backlog.r8_525.ac01` (program `mg2798_models_dock_state` on mg_studio_tests, QT_QPA_PLATFORM=offscreen, TIMEOUT 300) inside the Qt guard of tests/privacy_provider_r7.cmake
- [X] T008 [US1] Build mg_studio_tests through the build token and run `backlog.r8_525.ac01` through the test token; change src/gui/panels.cpp only if a check fails

## Phase 4: Polish

- [X] T009 Run `governance.r6_test_honesty` (no PASS_REGULAR_EXPRESSION, so no honesty entry needed) and remove RESUME.md in the last commit of MG-2798

## Dependencies

T001 → T002 → T003 → T004/T005/T006 (same file, sequential) → T007 → T008 → T009.
