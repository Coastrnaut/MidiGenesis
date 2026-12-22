# Implementation Plan: Tell the musician what changed and what was sent (MG-1317, part 1 of 2)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Today (read on main):

- AC-1: connecting Claude sets `n.mode = NetworkMode::ApprovedRemote` and saves it (src/qt/claude_connect_service.cpp:176-184);
  accepting a local model offer turns Offline into LocalOnly (`StudioAiConnection::useLocalOffer`,
  src/gui/ai_connection.cpp:206-210). Both end in `StudioAiConnection::configurationChanged` (:511; the connect dialog's
  `connected` signal at :241, the offer at :227, the settings page through `AiConnectionWiring::providerSettingsChanged`
  at :796). Nothing tells the musician the mode changed. Mode names: `networkModeName` (src/qt/netpolicy.cpp:85,
  "offline" | "local" | "remote").
- AC-2: `loadProviderProfiles` (src/qt/provider_profiles.cpp:55-60) returns the default registry (the offline profile
  only) when the stored text is damaged, of another version or not a valid registry; `readJson` (:13-20) reports all
  of these as `store.absent`. Silent.
- AC-3: every studio send passes `ProviderChain::send` (src/qt/provider_factory.cpp:~140-170), which already feeds the
  factory-wide `SendReport` (MG-3799, include/midigenesis/ai/send_report.h: per route replaced, cut and network
  requests). The Provider studio shows it in the "What was sent" box (`studioSendReport`, src/gui/provider_studio.cpp:237,
  refreshed at :691 and :758). Nothing records which song content each destination received.
- AC-4: `ComposerSessionService::finishRefresh` (src/gui/composer_session.cpp:666-691) writes "Session %1 (%2): %3
  change(s) await your approval." from `Coordinator::proposals()`; the per-role outcomes are in
  `Coordinator::roleOutcomes()` (include/midigenesis/orchestration/coordinator.h:234, `RoleOutcome{role, stage, source
  model|mock|offline, fallback}` :171-181). The count of offline roles is not shown.
- AC-5: `startItems()` (src/shell/start_screen.cpp:72-80): "Recommended. Starts the AI connection: nothing is contacted
  until you accept, and you can always compose offline instead." It does not say the contact is from this computer.

Plan:

1. **Mode change alert (mg_qt + mg_gui)**: `qt::networkModeLabel(NetworkMode)` ("Offline" | "This computer only" |
   "Approved remote hosts") and `qt::networkModeChangeText(const NetworkSettings& before, const NetworkSettings& after)`
   returning `std::optional<QString>` (nullopt when the mode is equal) in netpolicy.h/.cpp: "Network mode changed from
   Offline to Approved remote hosts (api.anthropic.com)." (hosts: the allowlist hosts of `after`, only for
   ApprovedRemote). `StudioAiConnection` keeps `lastNetwork_` (read in `installStudioAiConnection`, :785, after
   construction) and in `configurationChanged` reloads the network settings, posts the text through
   `window_->alertCenter()->post(AlertKind::Provider, AlertLevel::Polite, text)` when it is set, and stores the new
   value. A failed save never reaches `configurationChanged` with a changed stored mode, so it announces nothing.
2. **Settings reset alert (mg_qt + mg_gui)**: `qt::ProviderProfilesState qt::readProviderProfilesState(QSettings&)` in
   provider_profiles.h/.cpp reads the `providerProfiles` group itself (no change to `readJson`, which the routing table
   shares): `Absent` (no version and no text), `Readable`, `Damaged` (text does not parse), `UnknownVersion` (version
   other than 1), `Invalid` (parses but `ProviderProfileRegistry::fromJson` refuses). `loadProviderProfiles` is
   unchanged in behaviour. `qt::providerSettingsResetText(state)`: "Provider settings were reset to offline only: the
   stored provider list could not be read (<reason>). It is kept until you connect again; connect a provider to replace
   it." `StudioAiConnection::announceStoredSettings()` (called once from `installStudioAiConnection`, after the window's
   alert center exists, mainwindow.cpp:698 before the shell at :777) posts it when the state is Damaged, UnknownVersion
   or Invalid; flag `resetAnnounced_` keeps it to once per studio session. Reading never writes the group.
3. **Data sent, by destination (mg_core ai + mg_qt + mg_gui)**:
   - Qt-free `include/midigenesis/ai/send_destinations.h` + `src/ai/consent/send_destinations.cpp`:
     `RequestShare requestShare(const StructuredRequest&)` (counts only: notes, field names, tool arguments, free text)
     and the thread-safe `SendDestinations` (`add(const DestinationKey&, const RequestShare&)`, `rows()`, `text()`,
     `toJson()` with schema `mg.ai.send_destinations/1`). The share is read from the request as it reaches the adapter:
     each user turn text and each tool result content that parses as a JSON object with `music` or `tracks` is an
     MG-488 scoped context (`scopedContextFields`, its `note_events` count is the notes); a turn text with a `tempo: `
     line is an MG-179 summary (`summaryContextFields`, no notes); rows with count 0 are left out; tool arguments are the
     tool calls of assistant turns plus the tool results of user turns; a request with no field and no tool argument is
     free text only.
   - mg_qt `ProviderFactory`: `std::shared_ptr<mg::ai::SendDestinations> destinations_` beside `sendReport_`
     (provider_factory.h:289) and `const mg::ai::SendDestinations& sendDestinations() const`. In `build`
     (provider_factory.cpp ~:345-350), directly over the adapter, a counting wrapper `mg::ai::DestinationTallyProvider`
     (Qt-free, same header) is placed as the innermost provider but not pushed as a named layer, so `ChainRecord.layers`
     and every layer test stay unchanged; `chain->adapter_` stays the real adapter. It sees only requests that passed
     privacy, consent, budget and every other layer, i.e. requests handed to the provider (refused ones never reach
     it). The key: provider label (the route names of the SendReport text: "Claude API", "Local server", "Claude Code"),
     host (`QUrl(baseUrl).host()` for Claude and local; "this computer" for Claude Code), mock flag from the adapter.
   - mg_gui Provider studio: a label `studioSentByDestination` ("Data sent, by destination") under `studioSendReport`
     (provider_studio.cpp:237-240), set with `factory_->sendDestinations().text()` wherever `sendReport_` is set (:691,
     :758).
4. **Offline roles in the headline (mg_core orchestration + mg_gui)**: Qt-free `orch::OfflineRoles
   offlineRoles(const std::vector<RoleOutcome>&)` in coordinator.h/.cpp (`roles` distinct role names, `offline` those
   whose last outcome has `source == "offline"`) and `std::string offlineRolesText(const OfflineRoles&, bool
   offlineSession)` ("2 of 5 roles ran offline." | "No role ran offline." | "All roles ran offline (offline
   session)."). `finishRefresh` appends it to the Completed and BudgetExhausted headline (offline session:
   `providerMode_ == "offline"`).
5. **AI choice text (mg_core shell)**: the `compose_ai` description in `startItems()` becomes "Recommended. Contacts the
   AI provider from this computer, only after you connect: nothing is contacted until you accept, and you can always
   compose offline instead." `startChoiceSaysWhereAndWhen(std::string_view)` (start_screen.h) is the predicate the
   test and its planted fault use (contains "from this computer" and "only after you connect").

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core ai (context_scope, send_report pattern), mg_core orchestration (coordinator), mg_core
shell (start_screen), mg_qt (netpolicy, provider_profiles, provider_factory), mg_gui (ai_connection, accessible_alerts,
provider_studio, composer_session); test providers `ai::ScriptedModelProvider` (provider.h:213)
**Storage**: none new; the destination list is in memory for the studio window's run (spec Edge Cases, AC-3 scope); settings are only read
**Testing**: Qt-free `studio_disclosure_check` (tests/core_standalone/studio_disclosure_check.cpp, `core.studio_disclosure`
in tests/privacy_provider.cmake: requestShare, SendDestinations, offlineRoles); Qt-free `start_choice_contact_check`
(tests/core_standalone/start_choice_contact_check.cpp) registered in tests/online_offer.cmake as
`backlog.cap_0031.ac05_show_pressing_ai_choice_contact_prov`; four offscreen GUI files in tests/gui with hand aliases
in tests/qt/CMakeLists.txt: test_network_mode_alert (ac01), test_provider_settings_reset_alert (ac02),
test_sent_by_destination (ac03), test_offline_role_headline (ac04); regressions core.shell_start_screen,
test_provider_profiles_store, test_provider_studio, test_composer_session, test_ai_connection_e2e, test_start_screen
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core
**Constraints**: zero network in tests (scripted providers, planted settings files in QTemporaryDir); mocks never count
as real models and are listed as mock; the record holds counts and field names only; no settings writes on read;
mg_core Qt-free; no change to layer names
**Scale/Scope**: about 150 lines core, 60 qt, 80 gui; two Qt-free programs, four GUI files

## Constitution Check

- Qt-free core: share counting, the destination list, the offline role count and the start text are in mg_core; Qt only
  wires alerts and labels. PASS
- Offline default, consent, no silent fallback or switch, no resend: nothing new is sent; the tally only observes
  requests that passed consent and budget. PASS
- Privacy: the list keeps counts and field names, never note values, text, tool argument values, keys or addresses
  beyond the host name the network policy already shows. PASS
- Tests offline with scripted providers and planted settings. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/send_destinations.h        # new: RequestShare, requestShare, DestinationKey, SendDestinations, DestinationTallyProvider
src/ai/consent/send_destinations.cpp              # new (globbed by src/CMakeLists.txt; configure re-run)
include/midigenesis/orchestration/coordinator.h   # OfflineRoles, offlineRoles, offlineRolesText
src/orchestration/coordinator.cpp
include/midigenesis/shell/start_screen.h          # startChoiceSaysWhereAndWhen
src/shell/start_screen.cpp                        # compose_ai description
include/midigenesis/qt/netpolicy.h, src/qt/netpolicy.cpp                    # networkModeLabel, networkModeChangeText
include/midigenesis/qt/provider_profiles.h, src/qt/provider_profiles.cpp    # ProviderProfilesState, readProviderProfilesState, providerSettingsResetText
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp      # destinations_, sendDestinations(), unnamed tally wrapper
src/gui/ai_connection.h, src/gui/ai_connection.cpp                          # lastNetwork_, announceStoredSettings, alerts
src/gui/provider_studio.h, src/gui/provider_studio.cpp                      # studioSentByDestination label
src/gui/composer_session.cpp                                                # headline count
tests/core_standalone/studio_disclosure_check.cpp, tests/core_standalone/start_choice_contact_check.cpp
tests/privacy_provider.cmake, tests/online_offer.cmake
tests/gui/test_network_mode_alert.cpp, test_provider_settings_reset_alert.cpp, test_sent_by_destination.cpp, test_offline_role_headline.cpp
tests/qt/CMakeLists.txt                                                     # four aliases
```

**Shared with**: src/gui/composer_session.cpp and src/gui/provider_studio.cpp are edited by slot 8
(feat/r7-g115-studio-window; MG-2430 `aiChangeDecided` in composer_session.cpp/.h, provider studio panels): this plan
touches only `finishRefresh` and the "What was sent" box; merge after slot 8 or resolve by hunk. Batch P
(integ/w1-batch-p) touches neither file here; its MG-2356/2531/2983 work near the consent and payload views does not
touch provider_factory.cpp's `build` or send_report. include/midigenesis/orchestration/coordinator.h is shared with
every coordinator feature (one appended declaration block). MG-1318 (this group) edits src/qt/local_detect.cpp,
src/gui/ai_connection.cpp (`onDetected`) and the quick start wizard: ai_connection.cpp is shared with MG-1318 (different
functions). Names checked against slot 8, batch P and MG-1315/1316/1318/1339: none reused.

## Splits

- AC-3 (data sent by destination) is the largest part (core counter, factory wrapper, studio label). It is independent
  of AC-1, 2, 4, 5; if the group runs long the lead may move it to its own id (part 2 of 2 of this title, as the folder
  name suggests). No split is required to implement as planned.

## Complexity Tracking

None.
