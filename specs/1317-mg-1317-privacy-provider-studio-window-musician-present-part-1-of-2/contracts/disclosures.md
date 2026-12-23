# Contract: studio disclosures (MG-1317 part 1)

## Alerts (AlertCenter, kind Provider, polite)
- Mode change: "Network mode changed from <before label> to <after label>[ (<host>, <host>)]."
- Settings reset: "Provider settings were reset to offline only: the stored provider list could not be read
  (<damaged | unknown version | not a valid list>). It is kept until you connect again; connect a provider to replace it."

## Provider studio
- New label, object name `studioSentByDestination`, accessible name "Data sent, by destination", plain text, one line
  per DestinationRow (data-model.md), below `studioSendReport`.

## Composer session headline
- Completed / BudgetExhausted: "Session <status> (<mode>): <n> change(s) await your approval. <offline roles text>"

## Start screen
- `compose_ai` description contains "from this computer" and "only after you connect"; label, id, mnemonic and
  recommended flag unchanged.

## Qt-free API (names for tests)
- `mg::ai::requestShare`, `mg::ai::SendDestinations` (`add`, `rows`, `text`, `toJson` schema `mg.ai.send_destinations/1`),
  `mg::ai::DestinationTallyProvider`
- `mg::orch::offlineRoles`, `mg::orch::offlineRolesText`
- `mg::shell::startChoiceSaysWhereAndWhen`
- mg_qt: `networkModeLabel`, `networkModeChangeText`, `readProviderProfilesState`, `providerSettingsResetText`

## Tests (ledger names)
- `backlog.cap_0031.ac01_announce_network_mode_change_connect` -> mg_studio_tests test_network_mode_alert
- `backlog.cap_0031.ac02_announce_provider_setting_reset_afte` -> mg_studio_tests test_provider_settings_reset_alert
- `backlog.cap_0031.ac03_show_data_destination_received` -> mg_studio_tests test_sent_by_destination
- `backlog.cap_0031.ac04_show_offline_role_count_session_head` -> mg_studio_tests test_offline_role_headline
- `backlog.cap_0031.ac05_show_pressing_ai_choice_contact_prov` -> mg_core_tests start_choice_contact_check
- `core.studio_disclosure` -> mg_core_tests studio_disclosure_check
No CLI command or MCP tool is added or changed.
