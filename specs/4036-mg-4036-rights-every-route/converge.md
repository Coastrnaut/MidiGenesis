# Converge: MG-4036 (speckit-converge, 2026-12-23, after reader round 3)

Outcome: converged by reading; tasks.md unchanged by this step (no Convergence phase). After round 3 gate 1 (336579c95f, 4,764 of 4,764 passed) has since run the named tests of this feature, all green (ticks in tasks.md); what is still open stands open in tasks.md with its reason. "Test" names that test. Checked 15
FR, 7 SC, AC-1..AC-6 of the ledger and constitution I-VII.

| Item | Met by (code / test) | Gap |
|------|----------------------|-----|
| AC-1, FR-001 | src/orchestration/contextual_actions.cpp:730, src/gui/composer_session.cpp:326, src/cli/studio/studio_critique.cpp:210, src/ai/verbs.cpp:603 attach the material; test_send_rights_routes, core.send_rights | W5 and W11 cannot ask (lead ruling C, MG-4320) |
| FR-002 | src/core/provenance_rights.cpp `importOrigin`; core.send_rights `unreadableOriginCase` | none |
| FR-003 | src/ai/consent/send_rights.cpp `RightsBook::covers`, `checkRequest`; core.send_rights `bookCase` | none |
| AC-3, FR-004, FR-005, SC-003 | src/qt/provider_factory.cpp:141, src/qt/consent.cpp:193; `chainRefusesUnconfirmedImportedSong`, `gateGrantIsNeverARightsConfirmation` | none |
| AC-5, FR-006, SC-007 | src/gui/context_action_dialog.cpp:249, src/gui/composer_session.cpp:350, src/ai/consent/send_rights.cpp:162-172; W1 test_send_rights.cpp:145, W2 and W3 test_send_rights_routes.cpp:311 and :645 | none |
| FR-007 | src/cli/studio/studio_critique.cpp:210-216; cli.studio_critique.local_qwen case 7 | none |
| FR-008 | src/cli_ws/mcp_main.cpp `checkHeads`, `refusalNow`, `songWritten`; cli.ws_mcp_send_rights, cli.ws_mcp_send_rights_live | none |
| FR-009 | `appendSongRecord`; `contextualActionsAskOncePerSong` (folder that cannot be written) | none |
| FR-010 | no send after a refusal in any way; the No cases of W2 and W3 count 0 sends | none |
| FR-011 | tools/repo_check/checks/send_rights_routes.cpp; governance.send_rights_routes and _selftest | none |
| AC-6, FR-012 | include/midigenesis/ai/privacy_summary.h `kSendRightsStatement`; backlog.mg2356.ac02 with the planted narrower line; docs/cli/README.md, docs/mcp/README.md | no window shows the line: MG-4336 |
| AC-4, FR-013, SC-004 | `ownSongSendsExactlyAsBefore`, `olderProjectsSaveUnchanged`; cli.studio_critique.local_qwen case 8; "own song stays own" on every way of FR-015 | none |
| AC-2, FR-014, SC-002 | src/gui/document.cpp `markImport`, `followImportMark`; `windowImportsAskAnew`, `windowMarksAcrossARestart` | none |
| FR-015, SC-006 | the places plan.md lists under "Origin kept"; core.send_rights `planWays`, `mergeWays`, `buildWays`, `workspaceWays`; core.mcp_song_workspace_standalone `checkProposalKeepsTheOrigin`; `lockedImportStillAsksAfterAPlan` (W2 and W3) | songs made only from a decompiled plan or an imported chart: MG-4320 |
| SC-001 | W1, W2, W3, W4, W6 as above: 5 of 5 | none |
| SC-005 | the planted patches named in tasks.md | their logs come from the next build |
| Constitution I-VII | as in plan.md; no network, no spend, no Qt in mg_core | none |
