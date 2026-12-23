# MG-4227 layer 2 and MG-4279: resume notes (23 December 2026)

Branch `fix/mg-4279-local-only-claude-code` carries both features. All code, tests and spec text are written. **Nothing on it is built or
run.** No box is ticked for this work; tick one only with a saved log. Start in the build slot only when the lead says it is free.

## 1. Build

Configure first: there are new files in src/gui and tests/gui.

```text
cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests mg_qt_tests mg_core_tests midigenesis_ws midigenesis
```

Never built before, so compile errors are most likely in: src/gui/network_mode_link.cpp, src/gui/ai_connection.cpp, src/qt/llm.cpp,
tests/gui/test_studio_chain_live_network.cpp, tests/gui/test_local_offer_asks_first.cpp, tests/gui/test_local_only_stops_claude_code.cpp.

## 2. Green run

`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "<regex>"` through the test token. The new and changed tests:

```text
^(test_local_offer_asks_first|test_local_only_stops_claude_code|test_offline_stops_claude_code|test_unchosen_network_mode|test_running_work_follows_offline|test_studio_chain_live_network|test_offline_switch_stops_sending|test_factory_ask|test_claude_cli_usage_reader|core.api_verb_route|core.factory_run|core.studio_provider_exit_table_(contract|runs|census)|cli.studio_critique.local_qwen|cli.studio_critique_s5a_loopback|governance.connection_sites)$
```

The areas around them:

```text
^(test_factory_panel|test_cli_send_preview|test_ai_verbs_gui|test_settings_window|test_composer_resume_run|test_ai_connection_e2e|test_mg4048_vary_keeps_paid|test_api_verb_route|test_verb_api_route_follows_limits|test_round4_accessibility_gate|test_claude_cli_studio_route|test_claude_cli_mg4067_reply_kept|test_claude_batch_route|test_claude_connect|test_claude_messages|test_streaming_claude|test_llm_client|test_local_compatible|test_local_detect|test_provider_local|test_provider_factory|test_cloud_regression|test_qnam_no_resend|test_redirect_allowlist|test_allowlist_no_bypass|cli.factory_cli_route|cli.factory_auto_usage|core.role_fallback_outcomes|core.role_run_report|governance.r6_cli_docs|gui.r6_connect_.*|ux\..*)$
```

Watch `runningProgramEnded` in test_offline_stops_claude_code: it failed once in slot-2b on 22 December, 23:53.

## 3. Red runs

`git apply C:/GIT/MidiGenesis-tmp/spec-handover/planted-4227-and-4279.patch`, build once, set one switch at a time to 1 and see its tests fail;
then `git apply -R` the same patch and build again. Never commit it. Use no other patch from that folder for this branch, except
planted-4227-sites.patch (governance.connection_sites, needs no build).

| Switch | Must fail |
|---|---|
| MG_PLANT_4227_SAME_WINDOW | test_studio_chain_live_network runningCallStoppedFromThisWindow; test_offline_switch_stops_sending runningRequestCancelled; core.api_verb_route |
| MG_PLANT_4227_ROUTES_OPEN | test_studio_chain_live_network claudeRoutesRefusedAfterOffline, retryRefusedAfterOffline, heldChainRefusedAfterOffline |
| MG_PLANT_4227_READ_ONCE | test_studio_chain_live_network nextRequestOfALoopRefused |
| MG_PLANT_4227_ANSWER_LOST | completeAnswerKeptOverHttp; factoryCompleteAnswerKeptOnOffline; runningCompleteAnswerKept |
| MG_PLANT_4227_HTTP_WATCH_OFF | runningCallStoppedByOffline, runningListingStoppedByOffline |
| MG_PLANT_4227_LOOKUP_OPEN | offlineDuringTheNameLookup |
| MG_PLANT_4227_CRITIQUE_OPEN | cli.studio_critique.local_qwen (cases 7 and 8), cli.studio_critique_s5a_loopback |
| MG_PLANT_4227_CLI_WATCH_OFF, _LAST_LOOK_OFF, _NOT_CHARGED, _UNREADABLE_OPEN | test_offline_stops_claude_code |
| MG_PLANT_4227_USAGE_WATCH_OFF | test_claude_cli_usage_reader offlineStopsRunningReading; runningUsageReadingEndedByOtherWindow |
| MG_PLANT_4227_NOT_UNCERTAIN, _BATCH_GOES_ON | core.factory_run; test_factory_ask offlinePausesResumeGoesOn |
| MG_PLANT_4279_OFFLINE_ONLY | test_local_only_stops_claude_code |
| MG_PLANT_4279_BATCH_GOES_ON | core.factory_run |
| MG_PLANT_4279_MODE_NOT_ASKED | test_local_offer_asks_first |
| MG_PLANT_4279_NO_BUTTON | test_local_only_stops_claude_code refusalLeadsToSetting |
| planted-4279-turned-off-song-not-named.patch (own patch, no switch) | test_local_only_stops_claude_code turnedOffSongNamed |

## 4. After the runs

Save the logs as .txt in evidence/ of each feature (*.log is ignored by git), tick only what they prove, change "not run" and "written" in both
converge.md files. The checklists belong to the independent reader; the slug and spec path of MG-4227 in the ledger belong to the lead.

## Known and left open

- The last complete song of a batch together with Offline ends as factory.usage_unsettled and does not name Offline.
- Offline chosen while a chain waits before a retry ends as "cancelled ... nothing more was sent" in the same window. No studio chain
  retries by itself (MG-585).
- No test runs a command-line batch while "Local only" is stored; command-line batches through the API pause on net.offline.
- `studio critique s5a` has no own case for Offline while it runs (same call as case 8 of the local critique).
