# Converge: MG-4279 (23 December 2026, branch fix/mg-4279-local-only-claude-code)

The code was read against the spec. **Nothing is built or run yet**, so every row is "written", not "proven". T011 and T012 (build, green
run, red run) stay open. No other work is missing; no task was added.

Test names are cases of tests/gui/test_local_only_stops_claude_code.cpp unless another file is named.

| Item | Where in the code | Test | State |
|---|---|---|---|
| FR-001 | src/gui/ai_connection_wiring.cpp:166 (the one check); asked at src/qt/cli_studio_route.cpp:365, 501, 562, 1090, 1206, 1289, src/qt/factory_cli_route.cpp:26, 46, 119, src/gui/cli_send_preview.cpp:179, factory_ask_view.cpp:392, 403, studio_shell.cpp:1099, cli_route_settings_panel.cpp:138 | refusesEveryRoute, sendOfEarlierPreviewRefused, runPageRefused, askStepPaused, laterSongRefused, localOnlyJustBeforeStart | written |
| FR-002 | src/qt/cli_studio_route.cpp:346 | refusesEveryRoute (both messages) | written |
| FR-003 | src/qt/cli_studio_route.cpp:356, 480, 645, 653, 1301, 1333; src/qt/factory_cli_route.cpp:73; src/gui/ai_connection.cpp:898; src/ai/factory/factory_run.cpp:220, 239, 1237; src/gui/factory_ask_view.cpp:239 | runningSendStopped, runningCompleteAnswerKept, runningSongStopped, runningUsageReadingStopped, askStepPaused; tests/core_standalone/factory_run_check.cpp (MG-4279 cases) | written |
| FR-004 | src/gui/ai_connection_wiring.cpp:166 | othersWorkAsBefore; storedModeNoNotes in test_unchosen_network_mode.cpp; factoryUnreadableSettingsRefused in test_offline_stops_claude_code.cpp | written |
| FR-005 | the command line sets no check (src/cli_ws/factory_host.cpp unchanged); localserver, llm.cpp unchanged | cli.factory_cli_route, cli.factory_auto_usage (existing) | written |
| FR-006 | docs/guides/ai-composer.md:20; tooltip src/gui/panels.cpp:560 | none (text) | written |
| FR-007 | the stand-in program in every case; MidiGenesis-tmp/spec-handover/planted-4279.patch | refusesEveryRoute and the core cases must fail with it | red run open (T012) |
| SC-001 | as FR-001 | as FR-001, starts counted | not run |
| SC-002 | as FR-003 | the four running cases, limit 8 s, starts counted | not run |
| SC-003 | as FR-003 | runningCompleteAnswerKept | not run |
| SC-004 | as FR-004 | othersWorkAsBefore | not run |
| SC-005 | as FR-007 | T012 | not run |

Planted switches (patch only, never in the sources): `MG_PLANT_4279_OFFLINE_ONLY` (the check looks at Offline only) and
`MG_PLANT_4279_BATCH_GOES_ON` (a batch does not pause; seen by core.factory_run). planted-4227-and-4279.patch holds these and the
switches of MG-4227 for this branch, so one build serves both red runs.
