# Outside converge: MG-3953

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome converged (gaps 0)

Entry chain (MCP tool `song.propose` and the session tools on the song server `midigenesis_ws_mcp`):
src/cli_ws/mcp_main.cpp:353-360 (in-memory sessions, `sessionConfig.offersSong = true`, no root) and :367
`registerSongWorkspaceTools(registry, ProposeInput::ScoreOrCandidate)` -> src/mcp/tools/song_workspace_tools.cpp:424-454
(schema and description; handler `proposeScoreOrCandidate`) -> :176-210 -> `storeProposal` (:140-155, `ws::saveCandidate`,
locks and stale checked by the service). The text form keeps `propose` :158-172. Song listed and opened:
src/mcp/workspace.cpp:422-435 (root id `song`, `songToken`), discarded ids :44-47.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | mcp_main.cpp:353-360: `WorkspaceSessions::create` with no roots (root checks workspace.cpp:96-101 only for given roots) | mcp.propose_candidate; tier_gate; Passed (in-memory harness); mcp.ws_stdio_flow (case refinedSongById, real server); tier_gate; Passed | none; "no file written" is not asserted by a test | no |
| FR-002 | `workspace.list_projects` / `workspace.open_project` -> workspace.cpp:422-435 (song entry, token kept at open) | mcp.propose_candidate (ids.open, chain); Passed | entry name `song/<title>`; checked by the chain | no |
| FR-003 | song_workspace_tools.cpp:428-438 schema (required only base_revision), :180-186 | mcp.propose_candidate; mcp.ws_stdio_flow (runById); Passed | description :441-447 "Give the change in one way: score ..., or session_id with candidate_id ..."; cli.r6_toolsafety_audit (census golden) Passed | no |
| FR-004 | :210 `storeProposal(..., found->second.project.score)` | mcp.propose_candidate (chain: stored notes = candidate; same content hash as text; planted "unchanged song" fails at chain.stored_notes); Passed | - | no |
| FR-005 | :205-207 (start token, base and head must be equal) | mcp.propose_candidate (rules.stale old/new base; planted "start revision read at the proposal" fails); mcp.ws_stdio_flow (stale base); Passed | "the candidate started from ..., base_revision is ... and the song is at ...; list the projects again ..."; code checked | no |
| FR-006 | read-only :179; leave to propose = `candidate.write` grant mcp_main.cpp:346 and tool permission :454; locks and approval in `ws::saveCandidate` :144 | mcp.propose_candidate (rules.locked names the material; no-grant harness refused; main unchanged; planted "locks not checked" fails); Passed | `ws.service.locked` message; checked | no |
| FR-007 | :180-207 in the contract order: read-only, input combination, session, candidate (discarded / other session / unknown), other music, stale, locks; 256 discarded ids workspace.cpp:44-47 | mcp.propose_candidate (ids.*: unknown, discarded, undone, other_session, other_music, both, neither, session_only, candidate_only, unknown_session, oldest_forgotten, nothing_stored; planted "score wins" and "empty call accepted" fail); Passed | each refusal ends "nothing was stored"; codes checked | no |
| FR-008 | `propose` :158-172 unchanged, reached from :183 | mcp.propose_candidate (text part); core.mcp_song_workspace_standalone; test_mcp_workspace; tier_gate; Passed | - | no |
| FR-009 | roles keep the default `ProposeInput::ScoreOnly` (include/midigenesis/mcp/song_workspace.h:41; src/mcp/tools/role_tools.cpp:262) | mcp.propose_candidate (text.roles_entry); test_mcp_role_tools; tier_gate; Passed | old description :448-451; checked | no |
| FR-010 | `workspace.revise_song` not touched | test_mcp_workspace; Passed | - | no |
| SC-001 | as FR-004 via the real server | mcp.ws_stdio_flow refinedSongById; mcp.propose_candidate chain; Passed | - | no |
| SC-002 | as FR-005..FR-007 | mcp.propose_candidate (nothing_stored: 0 branches, 0 versions); Passed | - | no |
| SC-003 | census renewed for the one entry (studio_toolsafety_audit.cpp:142) | cli.r6_toolsafety_audit; tier_gate; Passed; governance.interface_index; generated-staleness,tier_fast,tier_gate; Passed | - | no |
| SC-004 | five planted servers, tests/core_standalone/mcp_propose_candidate_check.cpp:426-430 | mcp.propose_candidate; Passed | - | no |

## Gaps

None. tasks.md already holds an author Convergence phase (Phase 8, T015-T016, ticked); no new phase appended.

Observations (not gaps): no test asserts that the song server's sessions write no file (FR-001 holds by the empty root
list); `mcp.workspace.unknown_session` (unknown session id) is a code beside the seven of FR-007 and is tested.
