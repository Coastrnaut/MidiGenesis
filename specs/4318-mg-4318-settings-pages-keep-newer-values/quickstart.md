# Quickstart: check MG-4318

From the slot root, after a configure (one new test file) and a build of `mg_studio_tests`:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.mg_4318\."
```

1. On the commit with the tests only, these fail, which proves the faults: `ai_settings_keep_newer`, `local_save_changed_field_only`,
   `models_panel_keeps_newer`, `host_lists_keep_newer`, `model_for_the_provider_shown`, `newer_account_used`,
   `parameters_shown_in_models_panel`, `parameters_keep_newer`, `provider_studio_keeps_newer`. The controls pass:
   `detected_limit_must_fit`, `last_press_wins`, `reset_sets_all_limits`, `local_values_survive_typing`.
2. On the fix every test passes.

The planted faults are patches in C:/GIT/MidiGenesis-tmp/spec-handover:

| Patch | Must fail |
|---|---|
| planted-4318-ai-settings-old-copy.patch | `ai_settings_keep_newer`, `local_save_changed_field_only` |
| planted-4318-models-old-copy.patch | `models_panel_keeps_newer`, `newer_account_used`, `model_for_the_provider_shown` |
| planted-4318-models-old-network.patch | `host_lists_keep_newer` |
| planted-4318-parameters-all-limits.patch | `parameters_keep_newer` |
| planted-4318-parameters-not-shown.patch | `parameters_shown_in_models_panel` |
| planted-4318-studio-old-copy.patch | `provider_studio_keeps_newer` |

Neighbours that must stay green: `test_ai_settings_page`, `test_provider_studio`, `test_provider_parameters`,
`test_provider_parameters_panel`, `test_key_file_panel`, `test_settings_window`, `test_dock_consolidation`, `test_ai_connection_*`,
`test_batch_*`, and the named tests of MG-4104, MG-4110, MG-4280, MG-4281, MG-4286 and MG-4287.

See [contracts/what-a-save-changes.md](contracts/what-a-save-changes.md) for the expected changes.
