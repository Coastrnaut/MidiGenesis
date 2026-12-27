# Outside converge: MG-2518
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (10)
Skill result: tasks_appended (Phase 7, T017..T017)

Entry chains used below:
- (G) studio window: src/gui/studio_shell.cpp:1507-1511 Offline fallback panel's handoff opener -> `openOfflineHandoff`
  src/gui/provider_handoff_dialog.cpp:253 -> button `handoffApply` :88/:113 -> `handOff` :211 -> `orch::applyHandoff` :222
  -> src/orchestration/provider_handoff.cpp:218 (approval event written by the helper at :40). Also
  src/orchestration/roles/role_configuration.cpp:340 (role apply).
- (C) studio CLI: src/cli/studio/studio_core_host_main.cpp:55/:63 `hostMain` -> src/cli/studio/studio_commands.cpp:229
  `addProviderCommands` -> src/cli/studio/studio_provider.cpp:1405 row `handoff show` -> `cmdHandoffShow` :1061 ->
  `orch::handoffApprovals` :1071 (provider_handoff.cpp:332) and `listCandidates` + `candidateRecordToJson` :1079-1087.
- (L) the launch step `orch::launchAssignedTask` src/orchestration/task_launch.cpp:52 has NO product caller: the only
  callers are tests/core_standalone/handoff_launch_check.cpp (grep over src/ finds only its definition). The spec defers
  the studio's continuation to a GUI split, but no product entry point reaches it at this commit.
Gate tests (labels `tier_gate`, Passed in gate 2): `backlog.r8_245.ac01`, `backlog.r8_245.ac02` (tests/privacy_provider.cmake:176-181,
source tests/core_standalone/handoff_launch_check.cpp), `cli.r8_245_handoff_show` (tests/cli/studio/provider/provider.cmake:82-83,
source tests/cli/studio/handoff_show/handoff_show_check.cpp), `core.provider_handoff`, `test_provider_handoff_dialog`.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | (L) only | not reached | backlog.r8_245.ac01 (tier_gate) | Passed | dialog status "each moved task uses the new provider when it next runs" (provider_handoff_dialog.cpp:230) | no test checks this text | not reached: no product continuation calls the launch step |
| FR-002 | (L) task_launch.cpp:57-70 refusals done/in_progress/unresolved/state | not reached | backlog.r8_245.ac01 | Passed | "... is done; its result is kept and it is never sent again" (task_launch.cpp:63) | ac01 checks code and "never sent again" (handoff_launch_check.cpp:155) | not reached |
| FR-003 | (L) task_launch.cpp:76-82 route from current assignment, `orch.launch.not_configured` | not reached | backlog.r8_245.ac01 | Passed | "... route is not configured; nothing was sent and no other provider is used" (:82) | ac01 code only (:189) | not reached |
| FR-004 | (L) task_launch.cpp:84 consent recheck | not reached | backlog.r8_245.ac01 | Passed | "the consent check ... has not succeeded; nothing was sent" (:84) | ac01 code only (:185) | not reached |
| FR-005 | (G) applyHandoff -> approval event `orch.handoff.applied` (provider_handoff.cpp:40, :218) | yes | backlog.r8_245.ac02; cli.r8_245_handoff_show | Passed; Passed | none in the dialog about the record | ac02 scope hash equals an independent SHA-256 (:258); CLI (handoff_show_check.cpp:144) | - |
| FR-006 | (L) stamp set in task_launch.cpp:88-100 | not reached | backlog.r8_245.ac02 | Passed | provenance `handoff` block, shown by (C) | ac02; cli.r8_245_handoff_show reads a stamped result planted by the test (handoff_show_check.cpp:129) | not reached: no product path produces a stamped result |
| FR-007 | (L) provenance from route only | not reached | backlog.r8_245.ac02 | Passed | none | ac02 old profile absent; CLI rejects a planted old-route row (:86, :154) | not reached |
| FR-008 | (L) task_launch.cpp:97 `orch.launch.stale_route` | not reached | backlog.r8_245.ac02 | Passed | "the approval ... does not hold ..." (:97) | ac02 code (:280, :286) | not reached |
| FR-009 | candidate_store.cpp:169 writes `handoff` only when set; :217-225 reads it as optional (every product candidate store path) | yes | backlog.r8_245.ac02; core.provider_handoff | Passed; Passed | none | ac02 byte-identical pre-feature shape; MG-461 core.provider_handoff unchanged | - |
| FR-010 | (G) approval payload; (C) read-out | yes | backlog.r8_245.ac02 | Passed | none | ac02 exact keys, no prompt/credential/path | - |
| FR-011 | n/a (process): scripted Mock providers, planted workspaces, planted MG-461 cases in ac01/ac02 | n/a | backlog.r8_245.ac01/ac02 | Passed | none | n/a | - |
| FR-012 | (C) `studio handoff show` approvals + results with provenance | yes | cli.r8_245_handoff_show | Passed | row help "the handoffs the person approved in a session ... reads only, sends nothing" (studio_provider.cpp:1405) | CLI schema + results check (handoff_show_check.cpp:146-154); help text not tested | - |
| SC-001 | as FR-001/FR-002 | not reached | backlog.r8_245.ac01 | Passed | as FR-001 | ac01 A's count 0 (core only) | not reached |
| SC-002 | as FR-006/FR-007 | not reached | backlog.r8_245.ac02 | Passed | as FR-006 | ac02 (core only) | not reached |
| SC-003 | as FR-008 | not reached | backlog.r8_245.ac02 | Passed | as FR-008 | ac02 (core only) | not reached |
| SC-004 | as FR-009 | yes | backlog.r8_245.ac02; core.provider_handoff; backlog.cap_0003.ac01_fail_middle_role_handoff_offline | Passed | none | ac02 byte identity | - |

## Gaps
1. FR-001: the launch step src/orchestration/task_launch.cpp:52 has no caller in src/; the studio's continuation does not
   use it (spec defers it to a GUI split). The dialog tells the person "each moved task uses the new provider when it next
   runs" (src/gui/provider_handoff_dialog.cpp:230), which no product path proves. Task T017. [money] [privacy]
2. FR-002: the done / in-progress / unresolved refusals live only in the unreached launch step (task_launch.cpp:57-70):
   a finished or uncertain task is not protected from a resend by this feature on a product path. [money] [lost-work]
3. FR-003: no-fallback route resolution (task_launch.cpp:76-82) not reached. [money] [privacy]
4. FR-004: consent recheck before the first call (task_launch.cpp:84) not reached. [privacy] [money]
5. FR-006: no product path stamps a result with the approval (task_launch.cpp:88-100); `handoff show` can only show stamps
   that tests plant.
6. FR-007: route-only provenance enforced only in the launch step. 
7. FR-008: stale-route refusal (task_launch.cpp:97) not reached. [money]
8. SC-001: proved only on the core helper. [money]
9. SC-002: proved only on the core helper.
10. SC-003: proved only on the core helper. [money]
