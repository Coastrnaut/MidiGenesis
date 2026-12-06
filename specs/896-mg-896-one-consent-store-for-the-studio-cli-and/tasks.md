# Tasks: One consent store for the studio CLI and the studio window (MG-896)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/consent-store.md](contracts/consent-store.md)
**Tests**: required (spec names `cli.r6_consent_single_store`); test-first.

## Phase 1: Setup

- [X] T001 Register the test program and CTest `cli.r6_consent_single_store` (mg_qt_tests; links mg_studio_cli, mg_qtsupport, mg_core) in tests/cli/studio/consent/consent.cmake and include it from tests/cli/CMakeLists.txt
- [X] T002 Set `MIDIGENESIS_CONSENT_STORE=<build>/test-consent/<test name>.json` for every test in the final block of tests/CMakeLists.txt (FR-013, test isolation)

## Phase 2: Foundational (blocks every story)

- [X] T003 Write the failing store unit checks (mode `store`) in tests/cli/studio/consent/consent_single_store.cpp: schema `mg.consent.store/1`, song grant identity (project, anchor, scope `mock`|`replay`), provider grant identity (provider|destination|model), damaged file fails closed and refuses record without overwrite, sorted output, no field outside the data model (FR-002, FR-009, FR-011)
- [X] T004 Declare the API in include/midigenesis/workspace/consent_store.h: `ConsentStoreFile` (path), `SongGrant`, `ProviderGrant`, `resolveConsentStorePath(settingsFile)`, record/find/list/revoke/revokeAll, import markers (FR-001, FR-013)
- [X] T005 Implement src/workspace/consent_store.cpp: JSON read (fail closed), lock file `<store>.lock` exclusive create with 25 ms steps up to 5 s and stale removal after 60 s, write `<store>.tmp-*` then replace, codes `ws.consent.store_damaged` and `ws.consent.store_busy` (FR-009, FR-014); add it to the mg_core source list in src/CMakeLists.txt
- [X] T006 Implement the song entry points in src/workspace/consent_store.cpp: `songConsentAnchor` (view preference `studio.consent`/`anchor`, 32 lowercase hex from std::random_device, made only on write), `recordSongConsent`, `findSongConsent` with the one-time import of a valid version 1 row (marker `song:<project>:<scope>:<16 hex of sha256(row)>`, original actor and time, `source` `imported`, row kept) (FR-002, FR-006, FR-008, FR-010)
- [X] T007 Add concurrency checks (mode `concurrent`: 2 threads x 20 records on separate handles, all present; a stale lock older than 60 s is removed) in tests/cli/studio/consent/consent_single_store.cpp (SC-005, FR-014)

## Phase 3: User Story 1 - read by the other route (P1)

- [X] T008 [US1] Write failing checks (mode `cross`) in tests/cli/studio/consent/consent_single_store.cpp: CLI `consent record --scope mock --i-agree` on an in-memory song is seen by the Qt ConsentStore `songGrant`; a window Persistent grant is listed in `consent show --json` `provider_grants`; a Session grant is not listed (SC-001)
- [X] T009 [US1] Route `consent record`, `consent show`, `provider send` and `provider show` through the store in src/cli/studio_provider.cpp and src/cli/studio_provider.h: map `ws.consent.store_damaged`/`store_busy` to `studio.consent.store_damaged`/`studio.consent.store_busy` (exit 3), add `provider_grants` (provider, destination, model, actor, recorded_at; sorted) to the consent show result and its result schema, dry run writes nothing (FR-003, FR-004)
- [X] T010 [US1] Make the Qt ConsentStore a facade in src/qt/consent.cpp and include/midigenesis/qt/consent.h: session grants in memory, Persistent via `recordProviderGrant`, `grantFor` via `findProviderGrant`, `songGrant(service, scope)` via `findSongConsent`, store path via `resolveConsentStorePath(settingsFile)` (FR-005, FR-013); add a `path` mode check for the three location rules

## Phase 4: User Story 2 - migration (P1)

- [X] T011 [US2] Write failing checks (mode `migrate`) in tests/cli/studio/consent/consent_single_store.cpp: a planted version 1 `replay` row is imported once with its actor and time and the row stays; a planted legacy QSettings key is imported (actor `studio`) and the key stays; a damaged row gives no grant; a song without rows gives no grant; a revoked migrated grant is not imported again (SC-002, SC-003)
- [X] T012 [US2] Import legacy QSettings `consent/*` keys once in the ConsentStore constructor (marker `settings:<legacy key>`), remove the legacy key on revoke and the legacy group on revokeAll, keep markers, in src/qt/consent.cpp (FR-007, FR-008)

## Phase 5: User Story 3 - no widening (P2)

- [X] T013 [US3] Write checks (mode `narrow`) in tests/cli/studio/consent/consent_single_store.cpp: `mock` consent on song A, song B (another in-memory song, and a song given A's project id but no anchor) is refused `studio.consent.required` on `provider send --provider mock:<file>` with 0 calls; a grant for model M does not cover model M2 (SC-003)

## Phase 6: User Story 4 - parity seams (P3)

- [X] T014 [US4] Mark `consent record` and `consent show` as seam commands with the shared entry points (`recordSongConsent(`, `findSongConsent(`, `recordProviderGrant(`, `findProviderGrant(`) in docs/lab/reference/cli/parity-map.json and make the dialog entries name the seam (FR-016)
- [X] T015 [US4] Regenerate docs/lab/reference/cli/parity-report.md with `mg_core_tests r6_cli_parity_check map <root> --write` and the CLI reference, catalogs and action audit through their update paths (docs/lab/reference/cli/studio-cli.md, command-catalog.md, studio-action-audit.*) (FR-016)

## Phase 7: Polish

- [X] T016 Update the consent section of docs/cli/provider-state.md (one per-user store, location rules, anchor, migration, revocation)
- [ ] T017 Run the feature tests and the existing consent, provider and parity tests (`cli.r6_consent_single_store`, `qt.*consent*`, `core.r6_studio_consent_flag`, `cli.r6_studio_provider*`, `governance.r6_cli_parity*`, `cli.r6_parity*`) and fix regressions; outputs of other commands byte-identical (FR-017); confirm `governance.qt_free_core` passes and the store path never resolves inside a song folder (FR-012, FR-015)

## Dependencies

T001-T002 → T003 → T004-T006 → T007; US1 (T008-T010) needs Phase 2; US2 (T011-T012) needs T010; US3 (T013) needs T009;
US4 (T014-T015) needs T009 and T010; T016-T017 last. No [P] markers: the tests share one file and the callers share the
store module.

## Implementation Strategy

MVP = Phase 2 + US1 (one store, both routes). Then US2 (migration), US3 (narrowing checks), US4 (parity), polish.

## Phase 8: Convergence

- [X] T018 Add two concurrent song-grant recorders (recordSongConsent on two in-memory songs, 10 records each) to the `concurrent` mode in tests/cli/studio/consent/consent_single_store.cpp so SC-005 is measured on song grants, not only provider grants, per SC-005 (partial)
