# Outside converge: MG-4105

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome converged

Entry point (studio window, Models panel): `ModelManager::setNetworkMode` panels.cpp:934 -> `editNetwork` :916-921 ->
`showStored` :1072 -> `emit providerChanged()` :1155. Composer run: mainwindow.cpp:673 (key source
`networkSettingsKey(models_->networkSettings())`) and :676 (connect providerChanged) -> composer_session.cpp:723-731
`ComposerSessionService::networkSettingsChanged` (key recorded at start, :468/:470). Claude API verb route:
ai_connection.cpp:1191 (connect providerChanged) -> :766-780 `StudioAiConnection::networkSettingsChanged` -> :825
`configurationChanged` -> :834 `leaveVerbApiRoute` (:784, `refuseNewSends` api_verb_route.cpp:230-233) and :835
`stopForbiddenVerbApiSends` (:791-805, `retire(why)` api_verb_route.cpp:220-228 for Offline / Local only / host removed,
amendment 001) -> `ApiVerbRoute::send` api_verb_route.cpp:240, refusal :250-252 and :266-269.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 changed settings end a running composer run; kept, no resend | Models panel -> mainwindow.cpp:676 -> composer_session.cpp:723-731 (`cancel()` :727) | test_running_work_follows_offline (offlineEndsRun, :162-176); tier_gate; Passed | "Offline stopped the run; the results that arrived are kept." checked (:170); "The network settings changed while the run was going." checked via otherChangeEndsHandedInRun (:243) | no |
| FR-002 equal settings do not end a run | same chain, :725 returns | test_running_work_follows_offline (equalSettingsKeepRun :180-192, noRunNothing :195-203); tier_gate; Passed | absence of both texts checked (:187-188) | no |
| FR-003 dropped route refuses later sends `route.api.retired` | Models panel -> ai_connection.cpp:1191 -> :766 -> :825 -> :834 -> api_verb_route.cpp:230 -> send :250-252 | core.api_verb_route (retireCase, api_verb_route_check.cpp:372-397); test_verb_api_route_follows_limits (setNetworkMode(Offline) then old send refused, :501-505); both tier_gate; Passed | "the AI settings changed after this Claude API route was made; nothing was sent; prepare the change again": code checked, exact text not compared by any test | no |
| FR-004 retire during a send cancels it (amendment 001: only for Offline / Local only / host removed) | ai_connection.cpp:835 -> :791-805 -> api_verb_route.cpp:220-228 (`cancel()`) | core.api_verb_route (retire during send :400-422, `route.api.stopped_by_settings`); test_verb_api_route_follows_limits; tier_gate; Passed | "the AI connection was set to Offline" checked (api_verb_route_check.cpp:419-421) | no |
| FR-005 scripted mocks only; planted faults caught | n/a (test/process) evidence tasks.md T007, plan.md Results | core.api_verb_route, test_running_work_follows_offline; tier_gate; Passed | - | no |
| SC-001 run ends within 10 s of Offline, 0 further requests | as FR-001 | test_running_work_follows_offline (QTRY 10000 ms :173, requests unchanged :174); tier_gate; Passed | - | no |
| SC-002 equal settings: not ended (1/1) | as FR-002 | test_running_work_follows_offline equalSettingsKeepRun; tier_gate; Passed | - | no |
| SC-003 retired route refuses 1/1, 0 provider sends | as FR-003 | core.api_verb_route (:384 `!o.providerCalled`); test_verb_api_route_follows_limits (:505-506); tier_gate; Passed | - | no |
| SC-004 both planted faults caught | n/a (process; one-off patch run, tasks.md T007) | not re-run in the gate (planted patches are outside the build) | - | no |

## Gaps

None. Notes: the exact `route.api.retired` message text is not compared by a test (the code is). SC-004 rests on the
author's planted-patch run recorded in tasks.md T007, which a gate cannot repeat.
