# Tasks: Tell the musician what changed and what was sent (MG-1317, part 1 of 2)

**Targeted test regex** (cycle-time rule 2, after the final `git merge main`):
`^(backlog\.cap_0031\.|core\.studio_disclosure$|core\.shell_start_screen$|test_provider_profiles_store$|test_provider_studio$|test_composer_session$|test_ai_connection_e2e$|test_start_screen$|test_provider_factory$)`
plus `ctest --preset agent-ninja-product` (tests/ and CMake files change).

**New tests**: `backlog.cap_0031.ac01_announce_network_mode_change_connect`,
`backlog.cap_0031.ac02_announce_provider_setting_reset_afte`, `backlog.cap_0031.ac03_show_data_destination_received`,
`backlog.cap_0031.ac04_show_offline_role_count_session_head`, `backlog.cap_0031.ac05_show_pressing_ai_choice_contact_prov`,
`core.studio_disclosure`. No CLI command or MCP tool changes.

**Rules for every test**: no network (scripted providers, planted INI files in a QTemporaryDir, planted detection
result); mocks never count as real models; each backlog test runs the real step (must pass its predicate) and a planted
copy with the step skipped (must fail the same predicate) and prints both results.

## Phase 1: Setup

- [ ] T001 Merge main into the group branch and re-read the shared files for slot 8 and batch P changes: src/gui/composer_session.cpp, src/gui/provider_studio.cpp, src/gui/ai_connection.cpp (MG-1318 edits `onDetected` there)

## Phase 2: Foundational (Qt-free, used by US3 and US4)

- [ ] T002 [P] Create include/midigenesis/ai/send_destinations.h and src/ai/consent/send_destinations.cpp: `RequestShare` {notes int64, fields sorted set, toolArguments int, freeTextOnly}, `requestShare(const StructuredRequest&)` (user turn texts and tool result contents that parse as a JSON object with `music` or `tracks` -> `scopedContextFields`, `note_events` count = notes; a turn text with a `tempo: ` line -> `summaryContextFields`; rows with count 0 left out; tool arguments = assistant tool calls + user tool results; "Never holds values or text"), `DestinationKey` {provider, host, mock; equality on all three}, thread-safe `SendDestinations` (`add`, `rows` in order of first use, `text` per data-model.md DestinationRow incl. "Nothing was sent this session." and "(mock, not a real model)", `toJson` schema `mg.ai.send_destinations/1`), and `DestinationTallyProvider(ModelProvider& inner, SendDestinations&, DestinationKey)` that adds `requestShare(req)` then forwards `send` unchanged
- [ ] T003 [P] Add `OfflineRoles {roles, offline}`, `offlineRoles(const std::vector<RoleOutcome>&)` (distinct role names; offline when the role's last outcome has `source == "offline"`; mock is not offline) and `offlineRolesText(const OfflineRoles&, bool offlineSession)` ("All roles ran offline (offline session)." | "No role ran offline." | "<offline> of <roles> roles ran offline.") to include/midigenesis/orchestration/coordinator.h (after `roleOutcomeToJson`, :182) and src/orchestration/coordinator.cpp
- [ ] T004 Write tests/core_standalone/studio_disclosure_check.cpp (requestShare on a scoped-context request, a summary request, a tool-loop request and a plain question; SendDestinations with 3 requests to 2 destinations incl. a mock gives the planted counts exactly (SC-003); offlineRoles with a repeated role and a mock role) and register `core.studio_disclosure` in tests/privacy_provider.cmake (mg_test_program / target_link_libraries mg_core / mg_apply_flags / add_test with PASS_REGULAR_EXPRESSION "studio_disclosure_check: OK", TIMEOUT 300)

## Phase 3: User Story 1 - Network mode changes are announced (P1)

**Independent test**: `backlog.cap_0031.ac01_announce_network_mode_change_connect`

- [ ] T005 [US1] Add `networkModeLabel(NetworkMode)` ("Offline" | "This computer only" | "Approved remote hosts") and `std::optional<QString> networkModeChangeText(const NetworkSettings& before, const NetworkSettings& after)` (nullopt when the mode is equal; hosts of `after`'s allowlist only for ApprovedRemote) to include/midigenesis/qt/netpolicy.h (beside `networkModeName`, :60) and src/qt/netpolicy.cpp
- [ ] T006 [US1] In src/gui/ai_connection.h/.cpp add member `std::optional<qt::NetworkSettings> lastNetwork_`, read once in `installStudioAiConnection` (:785) after construction; in `configurationChanged` (:511) reload `qt::loadNetworkSettings`, post `networkModeChangeText(*lastNetwork_, now)` when set through `window_->alertCenter()->post(AlertKind::Provider, AlertLevel::Polite, text)` (skip when the window or alert center is null), then store `now`
- [ ] T007 [US1] Write tests/gui/test_network_mode_alert.cpp (offscreen): a window on a planted settings file in Offline; accept a planted local model offer (`useLocalOffer`) -> exactly one alert naming "Offline" and "This computer only"; commit a planted Claude connection through `qt::StudioConnectCommitPort` with a test credential store and a scripted models port, then `configurationChanged` -> one alert naming "Approved remote hosts" and api.anthropic.com; a second `configurationChanged` with no change -> no new alert; a commit port that fails the settings write leaves the stored mode unchanged and `configurationChanged` posts no alert; planted: the same flow with the alert step skipped fails the predicate. Add the alias `backlog.cap_0031.ac01_announce_network_mode_change_connect COMMAND mg_studio_tests test_network_mode_alert` with the offscreen ENVIRONMENT in tests/qt/CMakeLists.txt (pattern at the MG-2213 alias, ~:559-562)

## Phase 4: User Story 2 - Settings reset is announced (P1)

**Independent test**: `backlog.cap_0031.ac02_announce_provider_setting_reset_afte`

- [ ] T008 [US2] Add `enum class ProviderProfilesState {Absent, Readable, Damaged, UnknownVersion, Invalid}`, `readProviderProfilesState(QSettings&)` (reads `providerProfiles/version` and `providerProfiles/json` directly; never writes; `readJson` at src/qt/provider_profiles.cpp:13-20 unchanged) and `providerSettingsResetText(ProviderProfilesState)` (contracts/disclosures.md wording) to include/midigenesis/qt/provider_profiles.h and src/qt/provider_profiles.cpp; `loadProviderProfiles` behaviour unchanged
- [ ] T009 [US2] In src/gui/ai_connection.h/.cpp add `announceStoredSettings()` with flag `resetAnnounced_`; call it once from `installStudioAiConnection` (:785); post the reset text (AlertKind::Provider, polite) for Damaged, UnknownVersion or Invalid
- [ ] T010 [US2] Write tests/gui/test_provider_settings_reset_alert.cpp (offscreen): planted INI files with damaged json, version 99 and an invalid registry each give one reset alert naming the reset and the stored text is byte-identical afterwards; a missing group and a readable list give none; a second `announceStoredSettings` gives none; planted skip fails. Add the alias `backlog.cap_0031.ac02_announce_provider_setting_reset_afte COMMAND mg_studio_tests test_provider_settings_reset_alert` in tests/qt/CMakeLists.txt; keep tests/qt/test_provider_profiles_store.cpp `corruptRegistryLoadsOfflineOnly` passing unchanged

## Phase 5: User Story 3 - What each destination received (P2)

**Independent test**: `backlog.cap_0031.ac03_show_data_destination_received`

- [ ] T011 [US3] In include/midigenesis/qt/provider_factory.h add `std::shared_ptr<mg::ai::SendDestinations> destinations_` beside `sendReport_` (:289) and `const mg::ai::SendDestinations& sendDestinations() const`; in src/qt/provider_factory.cpp `build` wrap the adapter first in `DestinationTallyProvider` (key: "Claude API" / "Local server" / "Claude Code"; host `QUrl(baseUrl).host().toLower()` or "this computer"; mock from `adapter->isMock()`) by setting `cur` and appending to `chain->owned_` without adding a name to `inner`, so `ChainRecord.layers` is unchanged and `chain->adapter_` stays the real adapter
- [ ] T012 [US3] In src/gui/provider_studio.h/.cpp add the label `studioSentByDestination` (accessible name "Data sent, by destination", plain text, word wrap) under `studioSendReport` (:237-240) and set it from `factory_->sendDestinations().text()` wherever `sendReport_` is set (:691, :758)
- [ ] T013 [US3] Write tests/gui/test_sent_by_destination.cpp (offscreen): a factory with two scripted-provider chains (a mock Claude API chain and a mock local chain at 127.0.0.1) sends a scoped-context request, a tool-loop request and a plain question, one of them through `StudioAiConnection::route` so the studio path is counted; a third request refused by the budget is not listed; the Provider studio label lists both destinations with the exact counts and "(mock, not a real model)"; before any send it reads "Nothing was sent this session."; planted: a tally that drops tool arguments or merges destinations fails the predicate. Add the alias `backlog.cap_0031.ac03_show_data_destination_received COMMAND mg_studio_tests test_sent_by_destination`; run test_provider_factory to show the layer lists are unchanged

## Phase 6: User Story 4 - Offline roles in the headline (P2)

**Independent test**: `backlog.cap_0031.ac04_show_offline_role_count_session_head`

- [ ] T014 [US4] In src/gui/composer_session.cpp `finishRefresh` (:666-691) append `offlineRolesText(offlineRoles(c.roleOutcomes()), providerMode_ == "offline")` to the Completed and BudgetExhausted headline (after "change(s) await your approval."); Cancelled and Failed texts stay unchanged
- [ ] T015 [US4] Write tests/gui/test_offline_role_headline.cpp (offscreen): a composer session with a scripted provider where two of five roles fall back offline -> headline contains "2 of 5 roles ran offline."; all roles answered -> "No role ran offline."; an offline session -> "All roles ran offline (offline session)."; planted headline without the count fails. Add the alias `backlog.cap_0031.ac04_show_offline_role_count_session_head COMMAND mg_studio_tests test_offline_role_headline`; keep test_composer_session passing (update its headline expectations only if they compare the whole text)

## Phase 7: User Story 5 - AI choice text (P3)

**Independent test**: `backlog.cap_0031.ac05_show_pressing_ai_choice_contact_prov`

- [ ] T016 [US5] Change the `compose_ai` description in src/shell/start_screen.cpp `startItems()` (:72-80) to "Recommended. Contacts the AI provider from this computer, only after you connect: nothing is contacted until you accept, and you can always compose offline instead."; add `bool startChoiceSaysWhereAndWhen(std::string_view)` to include/midigenesis/shell/start_screen.h and src/shell/start_screen.cpp
- [ ] T017 [US5] Write tests/core_standalone/start_choice_contact_check.cpp (the real description passes; planted descriptions without "from this computer" or without "only after you connect" fail; id, label, mnemonic and recommended flag unchanged) and register `backlog.cap_0031.ac05_show_pressing_ai_choice_contact_prov` in tests/online_offer.cmake (pattern at :17-21); check tests/gui/test_start_screen.cpp and tests/core_standalone/shell_start_screen_check.cpp for the old text and update only exact-text comparisons

## Phase 8: Polish

- [ ] T018 Re-run `cmake --preset windows-msvc-ninja` (new source and test files), build Release through the build token, run the targeted regex above and `ctest --preset agent-ninja-product`; report per test
- [ ] T019 Add one line each to docs/guides/privacy-security.md (where the Provider studio shows what was sent) only if that guide already describes the "What was sent" box; otherwise no doc change

## Dependencies

- T002 before T004, T011-T013; T003 before T014-T015; T005 before T006-T007; T008 before T009-T010.
- Stories are independent of each other; US1 and US2 both edit src/gui/ai_connection.cpp (do them in order).

## Parallel examples

- T002 and T003 (different core files); T005, T008, T016 (different files).

## Implementation strategy

MVP: US1 and US2 (P1, small). Then US4 and US5 (small). US3 last (largest; may be split off as part 2 of 2 by the
lead without touching the others).
