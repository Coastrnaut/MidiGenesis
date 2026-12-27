# Outside converge: MG-4036
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged (tasks.md unchanged)
Replaces the author-side converge.md of 2026-12-23 (after reader round 3); that one stays in Git history.

Chains used below (W = the spec's ways):
- W1 AI verbs tab: question src/gui/ai_verb_panel.cpp:592, No :615-617 -> transport check src/gui/api_verb_transport.cpp:77
  (record :114), src/gui/cli_verb_transport.cpp:50 (record :58); material src/ai/verbs.cpp:608.
- W2 contextual AI action: editor menu/toolbar QAction src/gui/context_ai_actions.cpp:63-68 -> dialog :205 ->
  `ContextActionDialog::createCandidates` src/gui/context_action_dialog.cpp:428, :437 -> `confirmRights` :391-424
  (material :399, covered :400, question :403, No :415, record :420, grant :424); request material
  src/orchestration/contextual_actions.cpp:786.
- W3 composer session: panel buttons src/gui/composer_session.cpp:1722-1723 -> :1762/:1764 -> `startFromBrief` :290 /
  `startFromPlan` :362 -> `start` :588 -> `chooseProvider` :626, :451 -> material :486, ask :488 -> `confirmSendRights` :506-531
  -> `MaterialTaggingProvider` :495.
- Chain and gate (every real connection): `ProviderChain::send` src/qt/provider_factory.cpp:149 (`checkRequest` first);
  consent gate src/qt/consent.cpp:236, :244 (`consent.rights_required`).
- W4 CLI: `studio critique run --provider local:qwen` src/cli/studio/studio_critique.cpp:215-221 -> host check
  src/cli_ws/studio_host.cpp:668-669.
- W6 MCP host: `midigenesis_ws_mcp` src/cli_ws/mcp_main.cpp:139 (flag), :252-301 (heads at start), :376-396 (every request).
- Rule: src/ai/consent/send_rights.cpp (`RightsBook::covers`, `checkRequest`, `questionText` :162-172), origin
  src/core/provenance_rights.cpp:24 (`keepImportOrigin`), import mark src/gui/document.cpp.

All tests below are tier_gate and Passed in gate 2: core.send_rights, test_send_rights_routes, test_send_rights,
cli.studio_critique.local_qwen, cli.ws_mcp_send_rights, cli.ws_mcp_send_rights_live, core.mcp_song_workspace_standalone,
governance.send_rights_routes (tier_fast,tier_gate), governance.send_rights_routes_selftest (tier_fast,tier_gate),
backlog.mg2356.ac01, backlog.mg2356.ac02.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | W1 verbs.cpp:608; W2 contextual_actions.cpp:786; W3 composer_session.cpp:486/:495; W4 studio_critique.cpp:69/:215 | yes | test_send_rights_routes `chainRefusesUnconfirmedImportedSong`, `ownSongSendsExactlyAsBefore`; core.send_rights | Passed | none (internal) | n/a | - |
| FR-002 | provenance_rights.cpp `importOrigin`, used by send_rights.cpp and document.cpp | yes | core.send_rights `unreadableOriginCase` | Passed | origin `unknown` in the question | core.send_rights | - |
| FR-003 | send_rights.cpp `covers`/`checkRequest`, used by provider_factory.cpp:149, studio_host.cpp:668, the verb transports | yes | core.send_rights `bookCase`; test_send_rights_routes | Passed | `send.rights_unconfirmed` | test_send_rights_routes | - |
| FR-004 | provider_factory.cpp:149 before any layer | yes | test_send_rights_routes `chainRefusesUnconfirmedImportedSong` (adapter 0 calls) | Passed | `send.rights_unconfirmed` | same | - |
| FR-005 | consent.cpp:236, :244 | yes | test_send_rights_routes `gateGrantIsNeverARightsConfirmation` | Passed | `consent.rights_required` | same | - |
| FR-006 | W2 context_action_dialog.cpp:403-424; W3 composer_session.cpp:506-531; W1 ai_verb_panel.cpp:592-621 | yes | test_send_rights_routes `contextualActionsAskOncePerSong`, `composerSessionAsksBeforeTheFirstSend`; test_send_rights (W1); core.send_rights (both texts) | Passed | "Nothing is sent unless you choose Yes. Your Yes covers this song for the AI actions in the editors and for composer sessions ..." / "... You are asked again for each send." (send_rights.cpp:166-170) | test_send_rights_routes, test_send_rights, core.send_rights | - |
| FR-007 | studio_critique.cpp:215-221 | yes | cli.studio_critique.local_qwen case 7 (exit 8, 0 connections; with flag 1 request) | Passed | "this song was imported from a file; give --send-rights-confirmed to confirm you may send it to the local ..." | cli.studio_critique.local_qwen | - |
| FR-008 | mcp_main.cpp:139, :252-301, :376-396; host writes via song_workspace_tools.cpp:138 | yes | cli.ws_mcp_send_rights (exit 2 / starts with flag, `send-rights: ... smf-import` line); cli.ws_mcp_send_rights_live A-E | Passed | "... --send-rights-confirmed to confirm you may send it to the connected client; nothing was served"; usage text mcp_main.cpp:57-65 | cli.ws_mcp_send_rights (stderr line) | - |
| FR-009 | `appendSongRecord` context_action_dialog.cpp:420, composer_session.cpp:527 | yes | test_send_rights_routes `contextualActionsAskOncePerSong` (unwritable folder, `send.rights_record_failed`, 0 calls) | Passed | `send.rights_record_failed` | same | - |
| FR-010 | refusals return, no retry or other provider: provider_factory.cpp:149, composer offline path | yes | test_send_rights_routes No cases (0 sends) | Passed | "Offline: ... nothing is sent" (composer status) | test_send_rights_routes | - |
| FR-011 | tools/repo_check/checks/send_rights_routes.cpp (process check over the sources) | n/a (build check, not a product path) | governance.send_rights_routes, governance.send_rights_routes_selftest (planted ways) | Passed | n/a | n/a | - |
| FR-012 | privacy line include/midigenesis/ai/privacy_summary.h:47-51 (`kSendRightsStatement`), read by src/ai/consent/privacy_summary.cpp; no window shows it yet (MG-4336, per the spec); pages docs/cli/README.md:3788, docs/mcp/README.md:18, docs/guides/privacy-security.md:316 | yes (the line; pages are docs) | backlog.mg2356.ac01, backlog.mg2356.ac02 (planted narrower line) | Passed | "Before any AI request sends imported material ... you confirm once per song and run ... Not covered yet: a song plan made ... with `mgl decompile`, or a chart made ... with `chart-import` ..." | backlog.mg2356.ac02; pages by reading only (docs) | - |
| FR-013 | own songs pass unchanged through every chain above | yes | test_send_rights_routes `ownSongSendsExactlyAsBefore`, `olderProjectsSaveUnchanged`; cli.studio_critique.local_qwen case 8 | Passed | none | n/a | - |
| FR-014 | src/gui/document.cpp `markImport`/`followImportMark` (studio File > Import MIDI, Open project) | yes | test_send_rights_routes `windowImportsAskAnew`, `windowMarksAcrossARestart`, `olderProjectsSaveUnchanged`; core.send_rights (mark) | Passed | the question is shown again | same | - |
| FR-015 | `keepImportOrigin` at mgl/compiler.cpp:1554, workspace/commands.cpp:91, workspace/merge_conflicts.cpp:263, mcp/tools/song_workspace_tools.cpp:138, arrange/clip_form.cpp:92, arrange/song_from_source.cpp:160, generators/harmonize.cpp:440, evolution/crossover_catalog.cpp:296, evolution/evolution.cpp:224, orchestration/state.cpp:606, orchestration/specialists/specialist_util.cpp:125 | yes | core.send_rights `planWays`/`mergeWays`/`buildWays`/`workspaceWays` (send_rights_check.cpp:364-556, each way "origin kept ... own song stays own"); core.mcp_song_workspace_standalone `checkProposalKeepsTheOrigin`; test_send_rights_routes `lockedImportStillAsksAfterAPlan` | Passed | none | n/a | - |
| SC-001 | W1, W2, W3, W4, W6 above (W5, W11 excluded by the spec, MG-4320) | yes | test_send_rights, test_send_rights_routes, cli.studio_critique.local_qwen, cli.ws_mcp_send_rights(_live) | Passed | as FR-006..FR-008 | as above | - |
| SC-002 | `covers` by song key and import mark | yes | core.send_rights ("grant for A covers B" planted), test_send_rights_routes `windowImportsAskAnew` | Passed | n/a | n/a | - |
| SC-003 | consent.cpp:236/:244, provider_factory.cpp:149 | yes | test_send_rights_routes `gateGrantIsNeverARightsConfirmation` | Passed | n/a | n/a | - |
| SC-004 | as FR-013 | yes | as FR-013 | Passed | n/a | n/a | - |
| SC-005 | planted faults (patches in MidiGenesis-tmp/spec-handover) | n/a (process) | the named tests above pass; the planted runs are outside the gate log (governance.send_rights_routes_selftest plants the declaration faults inside the gate) | Passed | n/a | n/a | - (process: planted-fault logs are not gate evidence) |
| SC-006 | as FR-015 | yes | as FR-015 (W2 and W3 locked-track case) | Passed | n/a | n/a | - |
| SC-007 | question texts send_rights.cpp:162-172 | yes | test_send_rights (W1), test_send_rights_routes (W2, W3), core.send_rights | Passed | as FR-006 | same | - |

## Gaps
None. Known limits the spec itself carries: W5/W11 read song plans and cannot ask (MG-4320); no window shows the
privacy line yet (MG-4336). SC-005's planted-fault runs are recorded outside the gate log (process, not a gap).
