#pragma once
// Shared workspace command contract (MG-322). Contract: specs/322-mg-322-workspace-service-api/contracts/service-api.md.
// One JSON request/response format for every front end - command line, studio and the assistant tool server - over the
// same WorkspaceService. The caller is bound by the host that executes the command (hostActor), never taken from the
// request: payload fields such as "actor" or "caller" are ignored, so an assistant cannot claim to be the person.
// Front ends never touch the database; `mg_repo_check workspace-access` enforces it. Part of mg_core: no Qt, no network.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr const char* kCommandSchema = "mg.workspace.command/1";

enum class Host { Cli, Gui, Mcp };
std::string_view hostName(Host h);  // cli | gui | mcp
// cli and gui act for the person; mcp acts as Actor::agent(agentRole). RP-179 C07-R3: cli is the non-interactive person
// (Actor::cli()), which clears a lock only when the command line adds the override (Actor::cli(true), --allow-lock-override).
Actor hostActor(Host h, std::string agentRole = "assistant");

// workspace.info, branch.list, branch.create, snapshot.read, change.stage, change.commit, revision.restore,
// history.list, checkpoint.create, checkpoint.latest.
const std::vector<std::string_view>& commandNames();

// {"schema":"mg.workspace.command/1","command":<name>,"params":{...}} ->
// {"schema":..., "ok":true, "result":{...}} | {"schema":..., "ok":false, "error":{"code":..., "message":...}}.
// Request errors: ws.command.schema, ws.command.unknown, ws.command.param; service errors are passed through.
Json executeCommand(WorkspaceService& service, const Json& request, const Actor& caller);

// Builders used by hosts and tests.
Json makeCommand(std::string_view name, Json params = Json::object());
Json branchToJson(const BranchRecord& b);
Json revisionToJson(const RevisionRecord& r, const RevisionToken& token);

}  // namespace mg::ws
