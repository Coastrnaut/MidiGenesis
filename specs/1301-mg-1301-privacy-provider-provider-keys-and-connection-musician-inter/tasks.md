# Tasks: One key ring, a choice of local models and a saved routing table (MG-1301)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/keys-and-routing.md

**Test regex (targeted run)**: `^(backlog\.cap_0015\.ac0[1-5]_.*|test_local_detect|cli\.r6_studio_keys(_redaction|_import)?|gui\.r6_keys_panel|backlog\.cap_0014\..*|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1301-mg-1301-privacy-provider-provider-keys-and-connection-musician-inter/RESUME.md

## Phase 2: Foundational

- [ ] T002 Declare `ClaudeKeySourceKind { Ring, SavedKey, None }`, `chooseClaudeKeySource(const std::optional<KeyRingLedger>&, const HasCredential&, bool savedPresent, std::string* label)`, `KeyRingPlatform { Windows, MacOS, Linux }` and `Result<std::string> keyRingLedgerLocation(const std::function<std::string(const char*)>& env, KeyRingPlatform)` with contract comments in include/midigenesis/ai/key_ring.h
- [ ] T003 Implement both in src/ai/keys/key_ring.cpp: usable ring key = "the active label, not removed, not exhausted, vault has(label)"; order ring → saved key → none; location = Windows `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio\keyring-ledger.json`, macOS `$HOME/Library/Application Support/MidiGenesis/MidiGenesis Studio/keyring-ledger.json`, Linux `$XDG_DATA_HOME` (else `$HOME/.local/share`) `/MidiGenesis/MidiGenesis Studio/keyring-ledger.json`; missing base variable → `keyring.no_location`

## Phase 3: User Story 1 - pick the second of several loaded local models (P1)

**Independent test**: `backlog.cap_0015.ac01_choose_among_several_loaded_local_mo`

- [ ] T004 [US1] Add `offersFor`, `offerById` (`detect.not_offered`, settings unchanged) and `LocalDetectResult::offers` in include/midigenesis/qt/local_detect.h and src/qt/local_detect.cpp, reusing the private `offerable`/`makeOffer`; fill `offers` from `r.models` where `offer` is set (both `Found` returns, :385 and :391); `chooseOffer` and `offer` keep their meaning (first offer)
- [ ] T005 [US1] Write tests/qt/local_offers_check.cpp: planted native v1 list with loaded chat A, loaded chat B, not-loaded C, embedding E → offers [A, B]; `offerById(B)` + `applyLocalOffer` names B, B's endpoint and loaded context; ids C, E, "zz" → `detect.not_offered`; single loaded model equals `chooseOffer`; zero network use (no transport); plant (offers limited to the first) must fail
- [ ] T006 [US1] Register `backlog.cap_0015.ac01_choose_among_several_loaded_local_mo` with `mg_add_backlog_qtest(... local_offers_check qt/local_offers_check.cpp)` and `target_link_libraries(local_offers_check PRIVATE mg_qtsupport)` in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - sends and the connection check use the key ring (P1)

**Independent test**: `backlog.cap_0015.ac02_let_connect_use_key_ring`

- [ ] T007 [US2] Add `struct ClaudeKeySource { mg::ai::ClaudeKeySourceKind kind; std::string label; QString announcement; std::optional<mg::Error> error; CredentialSource credential; }` and `resolveClaudeKeySource(std::shared_ptr<CredentialStore>, const QString& ledgerPath, const QString& savedTarget = kClaudeCredentialTarget, const QString& ringPrefix = kKeyRingCredentialPrefix)` in include/midigenesis/qt/key_ring_vault.h and src/qt/key_ring_vault.cpp: missing ledger file → no ring (old route); `loadKeyRingLedger` error → kind None with `keyring.ledger_corrupt` (no saved-key use); announcements "Claude key: ring <label>" / "Claude key: saved key"; ring credential reads only the resolved label; never holds key text
- [ ] T008 [US2] Write tests/qt/claude_key_source_check.cpp with an in-memory `CredentialStore` and scratch ledgers: ring only → Ring; saved only → SavedKey; both → Ring and `saved_key` unused; neither → None (`status.no_key`); all ring keys exhausted/removed/secret missing + saved → SavedKey; no ledger file → SavedKey (old route); corrupt ledger → error, not SavedKey; the returned `CredentialSource` yields the ring label's fake key; writing a new saved key through `StudioConnectCommitPort::storeKey` leaves the ring ledger bytes and ring secrets unchanged and vice versa (FR-008); no planted key text in any announcement; plant (only the single stored key read) must fail
- [ ] T009 [US2] Register `backlog.cap_0015.ac02_let_connect_use_key_ring` with `mg_add_backlog_qtest(... claude_key_source_check qt/claude_key_source_check.cpp)` and `target_link_libraries(claude_key_source_check PRIVATE mg_qtsupport Qt6::Network)` in tests/qt/CMakeLists.txt

## Phase 5: User Story 3 - keys panel and command line see one ring (P1)

**Independent test**: `backlog.cap_0015.ac03_manage_api_key_ring_gui`

- [ ] T010 [US3] Make `qt::defaultKeyRingLedgerPath()` in src/qt/key_ring_vault.cpp return `mg::ai::keyRingLedgerLocation(processEnv, currentPlatform)` (QString from UTF-8; empty on `keyring.no_location`)
- [ ] T011 [US3] In src/cli_ws/studio_host.cpp `openKeyRing`: compute `defaultLedger` with `mg::ai::keyRingLedgerLocation` on Windows and macOS (same paths as today); on Linux without a test prefix return a read-only access (no vault, `defaultLedger` from the rule) instead of `studio.host.no_key_store`; `keys add/remove/caps` still refuse there with `studio.host.no_key_store`; the Qt-free host's existing refusals (tests/cli/studio/keys/keys_cli_check.cpp:407, :612) stay unchanged
- [ ] T012 [US3] Write tests/qt/ring_location_check.cpp: for planted environments of each platform `keyRingLedgerLocation` gives the documented path; `qt::defaultKeyRingLedgerPath()` equals the rule for this process; using the panel's operations (`addKey`, `setCap`, `saveKeyRingLedger`) on a scratch ledger, then `midigenesis_ws studio keys list --ledger <file> --json` (QProcess, test key prefix, no network) lists the label and cap; plant (panel writing a different file) must fail
- [ ] T013 [US3] Register `backlog.cap_0015.ac03_manage_api_key_ring_gui` in tests/qt/CMakeLists.txt with `add_test(... COMMAND mg_qt_tests ring_location_check $<TARGET_FILE:midigenesis_ws> <work dir>)` inside `if(TARGET midigenesis_ws)`, offscreen environment as in `mg_add_backlog_qtest`

## Phase 6: User Story 4 - the one saved key and the ring are reconciled (P2)

**Independent test**: `backlog.cap_0015.ac04_cli_key_ring_vs_gui_saving_one_api_k`

- [ ] T014 [US4] Add `std::function<bool()> hasSavedKey` to `KeyRingAccess` in src/cli/studio/studio_core.h; fill it in src/cli_ws/studio_host.cpp from the presence of `MidiGenesis/claude-api-key` (Windows Credential Manager; macOS Keychain; Linux: no port, present false; test prefix runs: `<test prefix>saved-key`; presence only, the secret is never read into memory beyond the platform call)
- [ ] T015 [US4] In src/cli/studio/studio_keys.cpp `cmdKeysList`: add `"saved_key": {"present": bool, "used": bool}` with `used` from `mg::ai::chooseClaudeKeySource`; absent port → present false; add `saved_key` to the required output schema of the `keys list` row (:503)
- [ ] T016 [US4] Add mode `saved_key` to tests/cli/studio/keys/keys_cli_check.cpp: planted saved key + two ring keys → present true, used false, both rows; ring emptied → used true; no saved key → present false; the transcript holds no planted key text; ledger bytes and secrets unchanged by listing; plant (listing without `saved_key`) must fail
- [ ] T017 [US4] Register `backlog.cap_0015.ac04_cli_key_ring_vs_gui_saving_one_api_k` (`r6_studio_keys_cli_check saved_key ...`, PASS_REGULAR_EXPRESSION "r6_studio_keys_cli_check: OK saved_key") in tests/cli/studio/keys/keys.cmake

## Phase 7: User Story 5 - edit and save the role routing table (P2)

**Independent test**: `backlog.cap_0015.ac05_edit_role_routing_table_studio`

- [ ] T018 [US5] Add `class RoutingTableStore` (`load()`, `Status save(const mg::orch::RoutingTable&)`: validate through `RoutingTable::fromJson(t.toJson())`, write group `routing`, `sync()`, read back and compare JSON; mismatch or write status error → `routing.save_failed` and the previous value restored) in include/midigenesis/qt/provider_profiles.h and src/qt/provider_profiles.cpp; `loadRoutingTable`/`saveRoutingTable` unchanged
- [ ] T019 [US5] Write tests/qt/routing_save_check.cpp on a scratch INI: role "bass" → a planted profile id and default offline, save, new store object `load()` equals; invalid edits (unknown role, offline-only role to a profile, bad profile id) refused with the MG-484 codes before save and the stored table byte-identical; read-only settings file → `routing.save_failed`, stored table unchanged; no `routing` group → all-offline table; plant (edit kept only in memory) must fail
- [ ] T020 [US5] Register `backlog.cap_0015.ac05_edit_role_routing_table_studio` with `mg_add_backlog_qtest(... routing_save_check qt/routing_save_check.cpp)` and `target_link_libraries(routing_save_check PRIVATE mg_qtsupport)` in tests/qt/CMakeLists.txt

## Phase 8: Polish

- [ ] T021 Add rows for the five new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them (kept sorted)
- [ ] T022 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (keys list output schema) and check it with `-DMODE=check` (0 defects); check test honesty for the new PASS_REGULAR_EXPRESSION test (tests/r6/end_user_paths/honesty-reasons.json if needed)
- [ ] T023 Build the touched targets through the build token and run the targeted regex above; record results in RESUME.md
- [ ] T024 Note the GUI splits (local model picker, route wiring in src/gui/ai_connection.cpp including FR-004's ring send wrapping and the once-per-connection announcement, routing editor) for the lead in RESUME.md

## Dependencies

- T002-T003 before US2, US3, US4. US1 and US5 are independent of them.
- US4 (T015) uses `chooseClaudeKeySource` from T003. US3 T011 and US4 T014 touch the same function: do T011 first.

## Parallel examples

- T004-T006 (local_detect), T018-T020 (provider_profiles) and T002-T003 (key_ring) touch disjoint files.

## Implementation strategy

MVP: Phase 2 + US2 (the ring becomes usable by the studio). Then US3/US4 (one store, reconciled listing), US1, US5.
