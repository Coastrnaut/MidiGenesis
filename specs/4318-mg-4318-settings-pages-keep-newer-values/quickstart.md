# Quickstart: check MG-4318

From the slot root, after a configure (one new test file) and a build of `mg_studio_tests`:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.mg_4318\."
```

1. On the commit with the tests only, these fail, which proves the faults: `ai_settings_keep_newer`, `local_save_changed_field_only`,
   `models_panel_keeps_newer`, `host_lists_keep_newer`, `model_for_the_provider_shown`, `newer_account_used`,
   `parameters_shown_in_models_panel`, `parameters_keep_newer`, `provider_studio_keeps_newer`. The controls pass:
   `detected_limit_must_fit`, `last_press_wins`, `reset_sets_all_limits`, `local_values_survive_typing`.
2. On the second commit with tests only ("red tests after the independent reading") these fail: `detect_asks_first`,
   `receiver_follows_the_provider`, `local_address_follows`, `typed_prices_stay`, `typed_model_then_replace_key`. The controls pass:
   `other_press_keeps_retention`, `applied_prices_as_a_whole`.
3. On the third commit with tests only ("red tests after the second independent reading") these fail: `provider_chosen_again`,
   `typed_again_is_stored`, `parameters_typed_again`. The control passes: `passing_through_stores_nothing`.
4. On the fix every test passes.

The planted faults are patches in C:/GIT/MidiGenesis-tmp/spec-handover:

| Patch | Must fail |
|---|---|
| planted-4318-ai-settings-old-copy.patch | `ai_settings_keep_newer`, `local_save_changed_field_only` |
| planted-4318-models-old-copy.patch | `models_panel_keeps_newer`, `newer_account_used`, `model_for_the_provider_shown` |
| planted-4318-models-old-network.patch | `host_lists_keep_newer` |
| planted-4318-parameters-all-limits.patch | `parameters_keep_newer` |
| planted-4318-parameters-not-shown.patch | `parameters_shown_in_models_panel` |
| planted-4318-studio-old-copy.patch | `provider_studio_keeps_newer` |
| planted-4318-retention-not-stored.patch | `provider_studio_keeps_newer`, row "transcripts" |
| planted-4318-retention-always-stored.patch | `other_press_keeps_retention` |
| planted-4318-detect-old-consent.patch | `detect_asks_first` |
| planted-4318-receiver-not-told.patch | `receiver_follows_the_provider` |
| planted-4318-local-address-kept.patch | `local_address_follows` |
| planted-4318-typed-prices-lost.patch | `typed_prices_stay` |
| planted-4318-model-message-lost.patch | `typed_model_then_replace_key` |
| planted-4318-models-provider-again.patch | `provider_chosen_again`, row "Models panel" |
| planted-4318-studio-provider-again.patch | `provider_chosen_again`, row "Provider studio" |
| planted-4318-number-again.patch | `typed_again_is_stored`, the 7 rows with numbers |
| planted-4318-text-again.patch | `typed_again_is_stored`, rows "model", "address", "workspace id" |
| planted-4318-ai-text-again.patch | `typed_again_is_stored`, the 4 rows "in AI settings" |
| planted-4318-parameters-again.patch | `parameters_typed_again` |
| planted-4318-leaving-stores.patch | `passing_through_stores_nothing` |

Neighbours that must stay green: `test_ai_settings_page`, `test_provider_studio`, `test_provider_parameters`,
`test_provider_parameters_panel`, `test_key_file_panel`, `test_settings_window`, `test_dock_consolidation`, `test_ai_connection_*`,
`test_batch_*`, and the named tests of MG-4104 (`test_offline_stops_claude_code`), MG-4110 (`test_unchosen_network_mode`), MG-4280, MG-4281, MG-4286 and MG-4287.

See [contracts/what-a-save-changes.md](contracts/what-a-save-changes.md) for the expected changes.
