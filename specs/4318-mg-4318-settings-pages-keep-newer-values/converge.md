# Outside converge: MG-4318

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (1)

Entry points (studio window, src/gui/mainwindow.cpp): Tools > Settings... (Ctrl+,) = `installSettingsWindow` mainwindow.cpp:936 ->
src/gui/settings_window.cpp:323; page "AI settings" :331-342 (`AiSettingsPage`, or `AiConnectionWiring::createAiSettingsPage`); page
"Provider parameters" :345-351 (`ProviderParametersPanel`, `applied` -> `ModelManager::reloadProviderSettings` :349); page "Providers" :353-
(the Models dock and Provider studio dock moved in). Models panel = `ModelManager` mainwindow.cpp:556 (dock "dockModels"). Provider studio =
mainwindow.cpp:680 (dock "dockProviderStudio"). Connect window parameters: src/gui/ai_connection.cpp:277.
Store paths: AI settings `stored()` src/gui/ai_settings_page.cpp:219 -> `save(now)` :223; Models panel `readStored` src/gui/panels.cpp:1064,
`editProvider` :1088, `editNetwork` :916, `showStored` :1072; parameters `ProviderParametersPanel` apply src/gui/provider_parameters_panel.cpp:220
-> `ProviderParameterStore::applyChanges` src/qt/provider_parameters.cpp:155 (limits rule :103); Provider studio `edit` src/gui/provider_studio.cpp:398.
Tests: 25 cases `backlog.mg_4318.*` (tests/qt/CMakeLists.txt:2058-2071, `mg_studio_tests test_mg4318_settings_keep_newer SLOT`, source
tests/gui/test_mg4318_settings_keep_newer.cpp, through the real `StudioWindow`); all tier_gate, all Passed in gate 2. Planted faults:
C:/GIT/MidiGenesis-tmp/spec-handover/planted-4318-*.patch, results in C:/GIT/MidiGenesis-tmp/big-gate-1223/work/plants/results.tsv.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 every save starts from the stored settings, changes only its own | the four store paths above | ai_settings_keep_newer, models_panel_keeps_newer, parameters_keep_newer, provider_studio_keeps_newer (each row names every stored key that differs); tier_gate; Passed | no message by design (Clarifications) | no |
| FR-002 AI settings: pinned model, local save/remove, detected model, key, two grammar boxes | settings_window.cpp:331 -> ai_settings_page.cpp:256 (`setPinnedModel`), :284 (grammar, `stored()` :285), :299 (`replaceKey`), :358 (`saveLocalConnection`, changed fields :359), :379, :427 (`useDetectedModel`, limit kept :432) | ai_settings_keep_newer (4 rows), local_save_changed_field_only, detected_limit_must_fit; Passed | - | no |
| FR-003 Models panel, every control | mainwindow.cpp:556 -> panels.cpp:1088 `editProvider` / :916 `editNetwork`; provider :653, text fields :660, limits :696, host lists, key file/account :1414 | models_panel_keeps_newer (row per control), host_lists_keep_newer, model_for_the_provider_shown, newer_account_used, local_values_survive_typing; Passed | - | no |
| FR-004 parameters: only changed; limit rules; Reset; other provider | settings_window.cpp:345 -> provider_parameters_panel.cpp:220 -> provider_parameters.cpp:155, :103 | parameters_keep_newer (2 rows), reset_sets_all_limits, parameters_of_another_provider (2 rows); Passed | - | no |
| FR-005 Provider studio, price row one setting, retention only by itself | mainwindow.cpp:680 -> provider_studio.cpp:398 `edit(change, writeRetention)`; prices :348 | provider_studio_keeps_newer, other_press_keeps_retention, applied_prices_as_a_whole; Passed | MG-4173 retention question; checked in other_press_keeps_retention | no |
| FR-006 last press wins, that setting only | as FR-001 | last_press_wins (3 pages); Passed | - | no |
| FR-007 page shows stored values; typed text kept with the named exceptions; typed prices kept, unused, said | ai_settings_page.cpp:221-237; provider_studio.cpp:244 (note), :929 | ai_settings_keep_newer, typed_model_then_replace_key, typed_prices_stay; Passed | "The typed prices are not applied yet and not used. Press Apply prices to use them." (provider_studio.cpp:244); checked (test :866-881, "not applied") | no |
| FR-008 Models panel shows/uses limits after Apply/Reset | settings_window.cpp:349, ai_connection.cpp:277 -> `ModelManager::reloadProviderSettings` | parameters_shown_in_models_panel, reset_sets_all_limits; Passed | - | no |
| FR-009 no key in output, no request | n/a in code (saves only); test helper `nothingSentNoKey` test :201-208 (requests 0, no "sk-ant" in the settings file) | at the end of every case; Passed | - | no |
| FR-010 tests go through the window and fail with planted faults | tests use `StudioWindow` (tests/support/studio_accounts.h) and press real widgets | 20 of 21 planted faults recorded: 19 caught; planted-4318-retention-always-stored "does not compile"; planted-4318-typed-prices-lost has no result (T016, T030, T040 open) | - | yes: two plants not shown to be caught (retention always stored, typed prices lost) |
| FR-011 Detect and "What is sent and to whom" use stored settings; text renewed on provider change | ai_settings_page.cpp:392-393 (`detectLocalModel`), :445 (`describeWhatIsSent(stored())`); renewal settings_window.cpp:340, src/gui/ai_connection_wiring.cpp:155 | detect_asks_first, receiver_follows_the_provider; Passed; plants detect-old-consent, receiver-not-told caught | the "What is sent and to whom" text; checked for its receiver | no |
| FR-012 Models panel local address/model follow the stored ones | panels.cpp:1072-1086 (`showStored`, :1076) | local_address_follows; Passed; plant local-address-kept caught | - | no |
| FR-013 pinned-model message stays readable | ai_settings_page.cpp:81 (`pinStatus_` line of its own) | typed_model_then_replace_key; Passed; plant model-message-lost caught | the pinned-model message; checked | no |
| FR-014 value chosen/typed again is stored; leaving stores nothing | src/gui/typed_again.h; panels.cpp:653, :660, :696; provider_studio.cpp:338, :376; ai_settings_page.cpp:359; provider_parameters_panel.cpp:128 | provider_chosen_again (2 rows), typed_again_is_stored (14 rows incl. pinned model and local address/model/context in AI settings), passing_through_stores_nothing, parameters_typed_again; Passed | - | no (note: parameters_typed_again covers 1 of the 5 numbers and the effort) |
| SC-001 lowered request limit survives every save | as FR-002..FR-005 | the four *_keeps_newer tests + parameters_keep_newer; Passed | - | no |
| SC-002 only the step's settings differ | as FR-001 | each row compares the full list of changed keys; Passed | - | no |
| SC-003 last press wins, also when the value was shown | as FR-006, FR-014 | last_press_wins, provider_chosen_again, typed_again_is_stored; Passed | - | no |
| SC-004 existing tests of these pages pass unchanged | n/a (process) | gate 2: test_ai_settings_page, test_provider_studio, test_provider_parameters, test_provider_parameters_panel, test_settings_window and the other neighbours of quickstart.md in the product suite, passed | - | no |
| Guide passage | n/a (doc): docs/guides/ai-composer.md:1441 "**Two windows or programs.** ..." | n/a | the guide sentence | no |

## Gaps

1. FR-010: two of the planted faults are not shown to be caught: planted-4318-retention-always-stored does not compile, and
   planted-4318-typed-prices-lost has no recorded run (T016, T030 and T040 are open). Both guard FR-005/FR-007 (retention, typed prices).

The gap is covered by open tasks (T029, T030, T039, T040), so no Convergence phase was appended. T036 is unticked, but its code
(ai_settings_page.cpp:359) and its test rows (typed_again_is_stored, AI settings rows) are in the gate and passed; only "Detect with an
address typed again" has no test. No gap touches money (the typed-prices plant is about stored prices, whose behaviour is tested by
typed_prices_stay), consent, lost work or wrong notes; the retention plant touches the transcript-retention consent question (MG-4173),
whose behaviour is tested by other_press_keeps_retention.
