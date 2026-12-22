#pragma once
// MCP resources and prompts (MG-197). Contract: specs/197-mg-197-mcp-resources-and-prompts/contracts/resources-prompts.md.
// Versioned reference material under the custom scheme midigenesis:// (MGL guide, MGL JSON schema, engine catalog, composer
// workflow) plus a project-summary template addressed only by opaque session and project ids, and original prompt templates whose
// user-supplied arguments are validated, bounded and escaped inside delimited <user_data> blocks. Nothing is read from disk to
// serve a resource; no file, path or URL is accepted. Toolservice layer: no Qt, no I/O.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::mcp {

class ToolRegistry;
class WorkspaceSessions;
class PermissionPolicy;

inline constexpr std::size_t kMaxResourceUriBytes = 512;
inline constexpr std::size_t kMaxPromptGoalChars = 1000;
inline constexpr std::size_t kMaxPromptStyleChars = 80;

struct StaticResource {
    std::string uri, name, title, description, mimeType;
    std::string text;  // content
    // MG-2366: the one read-only capability that gates this resource (listed and read only when granted): catalog.read.
    std::string capability;
};
// MG-2366: the read-only capability that gates the project-summary template (also required inside a session restriction).
inline constexpr const char* kSummaryTemplateCapability = "score.read";
// The static resources, in listing order (guide, schema, engine catalog, composer workflow).
const std::vector<StaticResource>& staticResources();

// A refused resource or prompt request: always JSON-RPC -32602 with `data` (uri, argument or reason).
struct ResourceError {
    std::string message;
    Json data;
};

// MG-2366: only the entries whose capability `permissions` grants are listed; the no-argument forms use the default policy
// (every read capability granted, so the full MG-197 lists).
Json resourceListJson(const PermissionPolicy& permissions);          // array of Resource objects
Json resourceTemplateListJson(const PermissionPolicy& permissions);  // array of ResourceTemplate objects
Json resourceListJson();
Json resourceTemplateListJson();
struct ReadResult {
    Json contents;      // array with one {uri, mimeType, text}
    bool personal = false;  // project summary (private, not cacheable)
};
// Reads a resource; session-bound reads use `workspace` and honour `permissions` (score.read, narrowed by the session restriction);
// static reads need their declared capability (catalog.read). MG-2366: a URI is answered only when the lists offer it.
std::optional<ReadResult> readResource(const Json& uri, WorkspaceSessions* workspace, const PermissionPolicy& permissions,
                                       ResourceError& error);

Json promptListJson();
// prompts/get: validates the name and the arguments object; returns {description, messages}.
std::optional<Json> getPrompt(const Json& name, const Json& arguments, ResourceError& error);

// Escapes &, < and > (the only characters that could forge a <user_data> boundary).
std::string escapeUserData(const std::string& text);

void registerGuideTools(ToolRegistry& r);  // guide.read (read only, catalog.read)

}  // namespace mg::mcp
