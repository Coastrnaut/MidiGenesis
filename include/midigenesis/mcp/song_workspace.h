#pragma once
// MCP song-workspace bridge (MG-331). Contract: specs/331-mg-331-mcp-bridge/contracts/song-workspace-tools.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("workspace-enabled MCP reads snapshots and submits candidates; approval remains
// user-only"; front ends never touch the database).
// Tools a host registers only when it binds a song workspace (ServerOptions::songWorkspace); they are not part of the
// built-in registry, so the stdio server, its catalog and its documentation are unchanged:
//   song.info, song.read, song.history  - read only, default grant score.read;
//   song.propose                        - candidate.write (user grant at launch): stores a complete changed score as a
//                                         candidate on a new draft branch, prepared against a revision token.
//   song.export (MG-626)                - score.read: returns a candidate the person approved (their `approval`
//                                         version with the candidate's content) as MGL text and a Standard MIDI
//                                         File in the result; refused (mcp.song.not_approved) before approval.
//   song.compose_draft (item 12)        - candidate.write: composes a full song offline (built-in engines, never a
//                                         provider) with critique/revision rounds (MG-375 workflow, MG-374 loop); every
//                                         stage and kept round is a candidate on its own draft branch, main unchanged.
// The built-in mgl.compile_candidate (MG-626) also stores song candidates here when given a revision token.
// Every operation runs through the shared command contract or the workspace service as the assistant agent bound by the
// host (ws::hostActor(Host::Mcp)): arguments never carry an actor, a path, a file name or database text (closed input
// schemas refuse extra fields), and the service refuses agent commits to main, approvals, lock changes, stale tokens
// and locked material. There is no MCP tool that approves, restores or changes locks; the person approves candidates in
// the studio (StudioDocument::acceptStoredCandidate). Toolservice layer: no Qt, no network.
// MG-654 (R6-025): registerSongMergeTools adds song.merge and song.promote (project_mutation, project.mutate). A host
// calls it only when the person started it naming a target branch (midigenesis_ws_mcp --grant-merge BRANCH, which also
// sets ServerOptions::songMergeTarget and grants project.mutate); a call naming another branch is refused
// (mcp.song.merge_target). They run the studio's merge and promotion checks and commit as the person against the
// client's base_revision (stale refused), refusing conflicts; contract:
// specs/654-mg-654-cli-and-mcp-promote-and-merge/contracts/mcp-promote-merge.md.
#include "midigenesis/mcp/tool_registry.h"

#include <set>
#include <string>

namespace mg::mcp {

// MG-3953: what song.propose takes. ScoreOnly: the complete changed score as text (the roles inside the studio have no session).
// ScoreOrCandidate (the song server): the score, or session_id with candidate_id of a candidate made in that session from the
// song of this workspace. The candidate keeps the revision at which the song was opened; that one, base_revision and the current
// one must be the same (ws.service.stale). Locks, permission, storing and approval are the same steps for both. Contract:
// specs/3953-mg-3953-mcp-propose-session-candidate/contracts/song-propose.md.
enum class ProposeInput { ScoreOnly, ScoreOrCandidate };
void registerSongWorkspaceTools(ToolRegistry& r, ProposeInput proposeInput = ProposeInput::ScoreOnly);
void registerSongMergeTools(ToolRegistry& r);  // MG-654: only under the person's --grant-merge
// MG-1711: the song tools a host leaves out of tools/list. Without the propose grant these are the tools that need
// candidate.write (song.compose_draft, song.propose); they stay registered so a call keeps its permission refusal.
std::set<std::string, std::less<>> songHostUnlistedTools(bool proposeGranted);
// MG-1713: the host's permission hint for candidate.write refusals (names midigenesis_ws_mcp --grant-propose).
std::string songHostPermissionHint();

}  // namespace mg::mcp
