# Outside converge: MG-4279

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry points: Models panel network mode "Local only" (src/gui/panels.cpp; tooltip :564-566); the Claude Code check
installed by src/gui/ai_connection_wiring.cpp:170-172 reads the stored mode per call (networkHoldFrom,
src/qt/cli_studio_route.cpp:466-475, LocalOnly -> hold); refusal code and words :445-463; running stop offlineStopped
:477-482 and OfflineWatch; factory batch rules src/ai/factory/factory_run.cpp:262, :288; the "Open the network mode
setting" button (src/gui/network_mode_link.cpp) used in src/gui/cli_send_preview.cpp, factory_ask_view.cpp,
factory_run_page.cpp, ai_verb_panel.cpp, ai_song_flow.cpp, cli_route_settings_panel.cpp; local-offer question
(ai_connection_wiring.cpp:104 sets LocalOnly only after an answer).

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 refuse every Claude Code use before start | cli_studio_route.cpp:488, :633; factory_cli_route.cpp:26, :52-54 | test_local_only_stops_claude_code (tier_gate) Passed (refusesEveryRoute, sendOfEarlierPreviewRefused, runPageRefused, askStepPaused) | - |
| FR-002 code net.local_only, names Local only | cli_studio_route.cpp:445, :459-463 | same, Passed | "the network mode is Local only and Claude Code sends to Anthropic ..." checked |
| FR-003 running program stopped (this or another window) | offlineStopped :477-482, OfflineWatch | same, Passed (runningSendStopped, runningSongStopped, runningUsageReadingStopped, runningCompleteAnswerKept) | "may be charged ... nothing is resent" checked |
| FR-004 no mode / Approved remote work as before; unreadable = hold | networkHoldFrom :466-475 | same, Passed (othersWorkAsBefore); test_unchosen_network_mode (tier_gate) Passed | - |
| FR-005 CLI batches and local models unchanged | CLI factory route unchanged | cli.factory_cli_route, cli.factory_auto_usage (tier_gate) Passed | - |
| FR-006 user guide sentence | docs/guides/ai-composer.md:20-28 | - (doc) | read: says Local only refuses and stops Claude Code |
| FR-007 stand-in only, planted fault | test-only | Passed; red runs recorded (T012, T018, T021) | - |
| FR-008 local-model question names the mode it sets | ai_connection_wiring.cpp:104 local offer | test_local_offer_asks_first (tier_gate) Passed | wording checked |
| FR-009 refusal button in six places | network_mode_link.cpp used by the six files above | test_local_only_stops_claude_code Passed (refusalLeadsToSetting, six places incl. the song flow) | "Open the network mode setting" checked; mode unchanged |
| SC-001..SC-007 | as above | the programs above Passed | - |

Money/egress: Local only now stops Claude Code (which sends to Anthropic) before start and while running; a request
already given is labelled possibly charged and never resent. No gap.

---

## Earlier converge in this folder (kept as written; not relied on)

# Converge: MG-4279 (23 December 2026, branch fix/mg-4279-local-only-claude-code)

The code was read against the spec. Update, 23 December 2026 (joint branch trial/offline-cost): built and run. The 183 joint tests,
which hold every test named below, passed on cef5a4eaf1 (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4279/joint-23dec-green.txt); the planted switches MG_PLANT_4279_OFFLINE_ONLY,
_BATCH_GOES_ON, _MODE_NOT_ASKED and _NO_BUTTON, each set alone, and planted-4279-turned-off-song-not-named.patch turned their tests red
(C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4279/joint-23dec-planted-switched.txt, C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4279/joint-23dec-planted-rounds.txt). Rows below say "proven" where those logs show it; FR-006
(text only) stays "written". T010 and T017 (the guide and tooltip words) have no log and stay open.

Test names are cases of tests/gui/test_local_only_stops_claude_code.cpp unless another file is named.

| Item | Where in the code | Test | State |
|---|---|---|---|
| FR-001 | src/gui/ai_connection_wiring.cpp:166 (the one check); asked at src/qt/cli_studio_route.cpp:365, 501, 562, 1090, 1206, 1289, src/qt/factory_cli_route.cpp:26, 46, 119, src/gui/cli_send_preview.cpp:179, factory_ask_view.cpp:392, 403, studio_shell.cpp:1099, cli_route_settings_panel.cpp:138 | refusesEveryRoute, sendOfEarlierPreviewRefused, runPageRefused, askStepPaused, laterSongRefused, localOnlyJustBeforeStart | proven |
| FR-002 | src/qt/cli_studio_route.cpp:346 | refusesEveryRoute (both messages) | proven |
| FR-003 | src/qt/cli_studio_route.cpp:356, 480, 645, 653, 1301, 1333; src/qt/factory_cli_route.cpp:73; src/gui/ai_connection.cpp:898; src/ai/factory/factory_run.cpp:220, 239, 1237; src/gui/factory_ask_view.cpp:239 | runningSendStopped, runningCompleteAnswerKept, runningSongStopped, runningUsageReadingStopped, askStepPaused; tests/core_standalone/factory_run_check.cpp (MG-4279 cases) | proven |
| FR-004 | src/gui/ai_connection_wiring.cpp:166 | othersWorkAsBefore; storedModeNoNotes in test_unchosen_network_mode.cpp; factoryUnreadableSettingsRefused in test_offline_stops_claude_code.cpp | proven |
| FR-005 | the command line sets no check (src/cli_ws/factory_host.cpp unchanged); localserver, llm.cpp unchanged | cli.factory_cli_route, cli.factory_auto_usage (existing) | proven |
| FR-006 | docs/guides/ai-composer.md:20; tooltip src/gui/panels.cpp:560 | none (text) | written |
| FR-007 | the stand-in program in every case; MidiGenesis-tmp/spec-handover/planted-4279.patch | refusesEveryRoute and the core cases must fail with it | proven: red with MG_PLANT_4279_OFFLINE_ONLY (refusesEveryRoute and 11 more) and _BATCH_GOES_ON (core.factory_run) |
| FR-003, "nothing resent, no other AI" | src/qt/cli_studio_route.cpp and factory_cli_route.cpp return the refusal and hold no second route | starts counted in the four running cases and in refusesEveryRoute | proven |
| FR-008 | src/gui/ai_connection.cpp:208 (which question), :216 (stores only an agreed mode), :651 (the words), :761-782 (asked again after a change) | tests/gui/test_local_offer_asks_first.cpp: saysThatItSetsLocalOnly, claudeCodeUsersAsked, eachAnswerStored, otherModesKept, turnedOnWhileOpen; turnedOffSongNamed in tests/gui/test_local_only_stops_claude_code.cpp (T019) | proven |
| FR-009 | src/gui/network_mode_link.cpp; used at src/gui/cli_send_preview.cpp:121, factory_ask_view.cpp:64, factory_run_page.cpp:198, ai_verb_panel.cpp:167, cli_route_settings_panel.cpp:100, ai_song_flow.cpp:600 | refusalLeadsToSetting (all six places since T020) | proven |
| US3 scenario 3 | the command line sets no check (src/cli_ws/factory_host.cpp) | cli.factory_cli_route, cli.factory_auto_usage (existing) | proven for the command line; no test runs a batch while "Local only" is stored |
| SC-001 | as FR-001 | as FR-001, starts counted | proven |
| SC-002 | as FR-003 | the four running cases, limit 8 s, starts counted | proven |
| SC-003 | as FR-003 | runningCompleteAnswerKept | proven |
| SC-004 | as FR-004 | othersWorkAsBefore | proven |
| SC-005 | as FR-007 | T012 | proven (MG_PLANT_4279_OFFLINE_ONLY red) |
| SC-006 | as FR-008 | test_local_offer_asks_first; red with MG_PLANT_4279_MODE_NOT_ASKED (T018) | proven (MG_PLANT_4279_MODE_NOT_ASKED red) |
| SC-007 | as FR-009 | refusalLeadsToSetting; red with MG_PLANT_4279_NO_BUTTON (T018) | proven (MG_PLANT_4279_NO_BUTTON red) |

Planted switches (patch only, never in the sources): `MG_PLANT_4279_OFFLINE_ONLY` (the check looks at Offline only),
`MG_PLANT_4279_BATCH_GOES_ON` (a batch does not pause; seen by core.factory_run), `MG_PLANT_4279_MODE_NOT_ASKED` (the question says
nothing about the mode and stores it) and `MG_PLANT_4279_NO_BUTTON` (the button is never shown). planted-4227-and-4279.patch holds these and the
switches of MG-4227 for this branch, so one build serves both red runs.
