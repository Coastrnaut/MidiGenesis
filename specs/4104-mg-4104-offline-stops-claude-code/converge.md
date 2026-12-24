# Outside converge: MG-4104

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Re-read at 8d6b3e0d23; every line reference below was checked in this copy. All tests run inside
test_offline_stops_claude_code (tier_gate, Passed in join-r1-product.log) unless named.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 refuse before preview | AI verbs / Create on the simple page -> CliRouteVerbTransport -> `CliStudioRoute::prepare` src/qt/cli_studio_route.cpp:488 `offlineRefusal` | refusesBeforePreview, Passed | "networking is off (offline mode), so Claude Code was not started and nothing was sent; to use it choose Approved remote in Models > Network mode" (cli_studio_route.cpp:454-464), checked by refusesOffline helper |
| FR-002 earlier preview refused | preview Send -> `CliStudioRoute::send` :633 (and :706 after Send pressed) | refusesBeforePreview, Passed; test_cli_send_preview (tier_gate) Passed | as FR-001 |
| FR-003 factory batch refused | src/gui/factory_ask_view.cpp:415 (arm), :432 (resolver); src/gui/studio_shell.cpp:1148 (Run page) | factoryResolversRefuse in the same program, Passed; test_factory_ask (tier_gate) Passed | code net.offline checked |
| FR-004 running send ended | Models panel mode box (src/gui/panels.cpp:582) -> ModelManager::providerChanged -> src/gui/ai_connection.cpp:1186 -> `stopForOffline` cli_studio_route.cpp:607; other window: OfflineWatch :792 | runningProgramEnded, runningCompleteAnswerKept, runningProgramEndedByOtherWindow, Passed; test_offline_switch_stops_sending (tier_gate) Passed | "... it may be charged; what arrived is kept and nothing is resent" (cli_studio_route.cpp:477-481), checked |
| FR-005 how to go online | cli_studio_route.cpp:462-463 | Passed | names only "Approved remote"; spec also names Local only, which the later MG-4279 made refuse Claude Code too. Superseded wording, consistent with MG-4279, no task |
| FR-006 no stored mode keeps old route | `networkHoldFrom` cli_studio_route.cpp:466-468 | noStoredModeOldRoute, Passed | - |
| FR-007 read at each send | src/gui/ai_connection_wiring.cpp:170-172 opens the settings file per call | runningProgramEndedByOtherWindow, Passed | - |
| FR-008 stand-in only, planted fault | test-only by design | plantedModeNotRead, Passed | - |
| FR-009 picking the shown entry stores it | src/gui/panels.cpp:582 `activated` -> pick -> setNetworkMode | noStoredModeOldRoute (pick Offline once, then net.offline), Passed | - |
| SC-001..SC-005 | as FR-001..004, FR-006, FR-008, FR-009 | same slots, Passed | - |

Privacy/egress/money: the refusal comes before any program start (0 starts asserted); the stop-while-running text
tells the person the request may be charged and nothing is resent. No gap.

---

## Earlier converge in this folder (kept as written; not relied on)

# Converge MG-4104
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

Entry points: studio Models panel network mode box (`src/gui/panels.cpp:576-582`, `ModelManager::setNetworkMode`); AI verbs panel
Send (`src/gui/studio_shell.cpp:1320-1339` -> `src/gui/ai_verb_panel.cpp:212` -> `confirmSend` :567 -> worker :631 ->
`src/gui/cli_verb_transport.cpp:134` -> `runPreview` -> `route_->prepare` :65 -> `src/qt/cli_studio_route.cpp:484`); Create on the simple
page goes to the same panel (`studio_shell.cpp:1343-1360`); factory view (`src/gui/factory_ask_view.cpp:415` arm, :432 resolver;
`studio_shell.cpp:1148` the Run page resolver). The check is installed by `src/gui/ai_connection_wiring.cpp:170-172` (reads the settings
file at every call). Gate test: `test_offline_stops_claude_code` (tier_gate, Passed, test-product.log #1722) unless named otherwise.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | verbs/compose chain above -> `cli_studio_route.cpp:488` `offlineRefusal` before the preview; :390 no program lookup while held | `refusesBeforePreview` (prepare and `CliRouteVerbTransport::send` refuse `net.offline`, no preview, 0 starts) (Passed) | "networking is off (offline mode), so Claude Code was not started and nothing was sent; to use it choose Approved remote in Models > Network mode" (`cli_studio_route.cpp:459-463`; `refusesOffline` checks code and "Models > Network mode") | - |
| FR-002 | preview dialog Send -> `CliStudioRoute::send` :617 -> :633 `offlineRefusal` before any start; :706 again after Send was pressed | `refusesBeforePreview` (earlier preview, `!started`), `sendPressedStartsNothing`, `singleSendOfflineJustBeforeStart` (Passed) | as FR-001 | - |
| FR-003 | `factory_ask_view.cpp:415` (arm), :432 (resolver); `studio_shell.cpp:1148` (Run page resolver) | `refusesBeforePreview` (arm), `factoryResolversRefuse` (both resolvers, via Plan/Start), `factoryRouteSendRefusedOffline`, `factoryRunPageSendRefusedOffline` (Passed) | `page->lastCode()` "net.offline" (`factoryResolversRefuse`) | - |
| FR-004 | Models panel -> `ModelManager::providerChanged` -> `src/gui/ai_connection.cpp:1185-1186` -> `CliStudioRoute::stopForOffline` :607; other window: `OfflineWatch` :792; failure text `offlineStopped` :477-482 | `runningProgramEnded` (net.offline, run_end cancelled, 1 start, stream kept), `runningCompleteAnswerKept`, `runningProgramEndedByOtherWindow` (Passed) | "... the request had been given to it, so it may be charged; what arrived is kept and nothing is resent" (`cli_studio_route.cpp:479-481`; `runningProgramEnded` checks "may be charged") | - |
| FR-005 | `offlineRefusal` :454-464 | `refusesBeforePreview`/`plantedModeNotRead` via `refusesOffline` (Passed) | names "Approved remote in Models > Network mode" only; Local only now also refuses Claude Code (MG-4279, later id), so it is no longer a way back online | - (wording narrowed by MG-4279, consistent) |
| FR-006 | `networkHoldFrom` `cli_studio_route.cpp:468` (nothing stored: no hold) | `noStoredModeOldRoute` (prepare succeeds) (Passed) | - | - |
| FR-007 | the check lambda opens the settings file at each call (`ai_connection_wiring.cpp:170-172`), called at prepare :488, send :633/:706, arm and resolvers | `runningProgramEndedByOtherWindow`, `runningUsageReadingEndedByOtherWindow` (mode stored by another writer is seen) (Passed) | - | - |
| FR-008 | stand-in program only (`stand_in` in the test) | `plantedModeNotRead` (planted `setOfflineCheck` returning false is caught) (Passed) | - | - |
| FR-009 | `panels.cpp:581-582` `currentIndexChanged` and `activated` -> `setNetworkMode` | `test_mg4318_settings_keep_newer` (`activated` on the shown Offline stores `network/mode`) and `test_mg4379_damaged_settings_file` (tier_gate, both Passed); `noStoredModeOldRoute` | placeholder "Not chosen yet" (MG-4436; `noStoredModeOldRoute` checks index -1) | - |
| SC-001 | as FR-001..003 | `refusesBeforePreview`: 4 entry points, `programStarts() == 0` (Passed) | - | - |
| SC-002 | as FR-004 | `runningProgramEnded` (ends well before the 60 s stand-in limit; `factorySendThenOffline` asserts < 8 s) (Passed) | - | - |
| SC-003 | as FR-006 | `noStoredModeOldRoute` (Passed) | - | - |
| SC-004 | as FR-008 | `plantedModeNotRead` (Passed) | - | - |
| SC-005 | as FR-009 | `noStoredModeOldRoute` (pick Offline once, prepare refuses `net.offline`) (Passed) | - | - |

## Gaps
None. (The two test gaps of the 2026-12-22 reading, resolvers and "what arrived is kept", are now covered by `factoryResolversRefuse`
and `runningProgramEnded`/`runningCompleteAnswerKept`.)
