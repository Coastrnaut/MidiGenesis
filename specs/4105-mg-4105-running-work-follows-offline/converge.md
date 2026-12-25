# Outside converge: MG-4105

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Re-read at 8d6b3e0d23 (line references checked in this copy).

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 changed settings end a running composer run | Models panel -> ModelManager::providerChanged -> src/gui/mainwindow.cpp:676 -> ComposerSessionService::networkSettingsChanged src/gui/composer_session.cpp:723-731 (cancel :727); key source mainwindow.cpp:673 | test_running_work_follows_offline (tier_gate) Passed (offlineEndsRun) | "Offline stopped the run; the results that arrived are kept." / "The network settings changed while the run was going." (composer_session.cpp:728-729), checked by offlineEndsRun |
| FR-002 equal settings keep the run | composer_session.cpp:725 returns | same, Passed (equalSettingsKeepRun, noRunNothing) | absence of both texts checked |
| FR-003 retired route refuses `route.api.retired` | Models panel -> src/gui/ai_connection.cpp:1191 -> StudioAiConnection::networkSettingsChanged :766 -> ApiVerbRoute::retire src/ai/api_verb_route.cpp:221-233 -> send refusal :293-294, re-check :309-310 | core.api_verb_route (tier_gate) Passed (retireCase); test_verb_api_route_follows_limits (tier_gate) Passed | refusal message checked in core.api_verb_route |
| FR-004 retire during a send cancels it | api_verb_route.cpp:221-228 (retiredStop_ stops the running call; amendment 001 scope) | core.api_verb_route Passed (retire during send) | - |
| FR-005 mocks only, planted faults | test-only by design | core.api_verb_route, test_running_work_follows_offline Passed | - |
| SC-001 ends within 10 s, 0 further requests | as FR-001 | test_running_work_follows_offline Passed (QTRY 10 s, request count unchanged) | - |
| SC-002 | as FR-002 | Passed | - |
| SC-003 1/1 refused, 0 provider sends | as FR-003 | core.api_verb_route Passed (`!providerCalled`) | - |
| SC-004 planted faults caught | process evidence (one-off patch, tasks.md T007); not part of the gate by design | - | - |

Egress/money: a stale route refuses before any send; a retired in-flight call is cancelled and never resent.
No gap.

---

## Earlier converge in this folder (kept as written; not relied on)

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
