# Quickstart: checking MG-4430

Build (with a build place): targets `mg_studio_tests mg_qt_tests`.

```text
ctest -N -R "mg4430|provider_settings|provider_parameters|mg_4318"
ctest -R "mg4430|provider_settings|provider_parameters|mg_4318"
```

| Test | Shows |
|---|---|
| `backlog.mg4430.limit_keeps_values` | another program stores 9000 against 8192: one setting differs; a later press changes only its own |
| `backlog.mg4430.panel_names_both` | the status line, and the three cases without it |
| `backlog.mg4430.other_fields_saved` | the address is saved; a context length that does not fit is refused |
| `backlog.mg4430.apply_keeps_limit` | Apply with another timeout, then with another context length |
| `test_provider_settings` (localModelSettingsForLargeModels) | a damaged value alone goes back; a request of 9000 against 8192 is not sent |
| `backlog.mg_4318.*` | unchanged, green |

## Planted faults (patch files in C:/GIT/MidiGenesis-tmp/spec-handover/, never in the repository)

| Patch | Fault | Must fail |
|---|---|---|
| `planted-4430-reset-at-save.patch` | the save resets the group | `limit_keeps_values`, `panel_names_both`, `apply_keeps_limit`, `test_provider_settings` |
| `planted-4430-reset-at-read.patch` | the read resets the group | the 4 studio tests, `test_provider_settings` |
| `planted-4430-reset-for-request.patch` | the request's connection is reset | `test_provider_settings` only |
| `planted-4430-no-note.patch` | the panel says "Ready" | `panel_names_both` only |
| `planted-4430-address-refused.patch` | an unchanged context length is checked | `other_fields_saved` only |
| `planted-4430-limit-lowered.patch` | every Apply lowers the limit | `apply_keeps_limit` only |
