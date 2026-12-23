#pragma once
// MCP host configuration generator (MG-198). Contract: specs/198-mg-198-mcp-host-configuration/contracts/host-config.md; user
// guide: docs/mcp/README.md (its host configuration reference part). Builds copy-pasteable registration text for Claude Code (`claude mcp add` command and a
// `.mcp.json` document) and Claude Desktop (`claude_desktop_config.json` document) from an absolute executable path, workspace
// roots and launch grants, plus the host-side tool names (`mcp__<server>__<tool>`, dots replaced by underscores) and a read-only
// allow-list derived from the registry. Pure text generation: no Qt, no I/O, never edits a host configuration file.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::mcp {

class ToolRegistry;

enum class HostKind { ClaudeCode, McpJson, ClaudeDesktop, All };
enum class HostScope { Local, Project, User };

// "claude-code" | "mcp-json" | "claude-desktop" | "all"; error mcp.hostconfig.bad_host.
Result<HostKind> parseHostKind(std::string_view text);
// "local" | "project" | "user"; error mcp.hostconfig.bad_scope.
Result<HostScope> parseHostScope(std::string_view text);

struct HostConfigRequest {
    HostKind host = HostKind::All;
    std::string name = "midigenesis";  // ^[A-Za-z0-9_-]{1,64}$
    std::string exe;                    // absolute drive path, e.g. E:\Apps\MidiGenesis\mcp\midigenesis_mcp.exe
    std::vector<std::string> roots;     // absolute drive paths, order kept
    std::vector<std::string> grants;    // launch-grantable capabilities, order kept, duplicates dropped
    HostScope scope = HostScope::Local; // Claude Code `--scope`
};

struct HostConfigOutput {
    std::string text;                   // stdout text (ASCII)
    std::vector<std::string> warnings;  // stderr lines
};

// Absolute Windows drive path (`X:\` or `X:/` prefix), not UNC, no `"`, no control characters, 3..1024 bytes. Errors:
// mcp.hostconfig.relative_path, mcp.hostconfig.unc_path, mcp.hostconfig.bad_path.
Status validateHostPath(std::string_view path);
// Windows command-line quoting (C runtime / CommandLineToArgvW rules): wraps in double quotes when the argument is empty or holds
// whitespace or one of & | < > ^ ( ) ; , %, doubling backslashes that precede the closing quote. Precondition: no `"`.
std::string quoteWindowsArg(std::string_view arg);
// `mcp__<server>__<tool>` with every character outside [A-Za-z0-9_-] replaced by `_` (observed in Claude Code 2.1.312).
std::string hostToolName(std::string_view server, std::string_view tool);
// Host names of every tool the server runs under the default (read-only) grants, i.e. whose capabilities are all in
// defaultGrants(); sorted by tool name. This is the allow-list for a read-only host session.
std::vector<std::string> defaultGrantAllowList(const ToolRegistry& registry, std::string_view server);
// True when a path component is `build` or `out`, or starts with `build-` or `cmake-build` (case-insensitive): hosts must run
// an installed copy, because Windows locks a running executable and a rebuild would fail.
bool looksLikeBuildTree(std::string_view path);

// The server entry (`command`, `args`; plus `"type": "stdio"` when `withType`).
Json hostServerEntry(const HostConfigRequest& request, bool withType);
std::string claudeCodeCommand(const HostConfigRequest& request);
Json mcpJsonDocument(const HostConfigRequest& request);
Json claudeDesktopDocument(const HostConfigRequest& request);

// MG-2367 connection readiness (contract: specs/2367-mg-2367-extends-mg-198-mcp-host-configuration-privacy-provider-conse/
// contracts/readiness-section.md). Four steps in fixed order: install, register, restart, handshake. state is one of "ready",
// "action needed", "to do by you", "not observed". Computed from the request alone (the build-tree rule above decides the
// install step); the handshake is always "not observed", because the generator never talks to a host.
struct ReadinessStep {
    int number = 0;
    std::string name;
    std::string state;
    std::string action;
};
std::vector<ReadinessStep> connectionReadiness(const HostConfigRequest& request);
// `// Connection readiness (...)` heading plus one `// N. <name> [<state>]: <action>` line per step, each ending in '\n'.
std::string renderReadiness(const std::vector<ReadinessStep>& steps);

// Validates the request (errors above plus mcp.hostconfig.bad_name, mcp.hostconfig.bad_grant) and renders the sections of the
// requested host, then the MG-2367 readiness section. Every JSON document is printed between `// --- begin NAME ---` and `// --- end NAME ---` lines.
Result<HostConfigOutput> renderHostConfig(const HostConfigRequest& request, const ToolRegistry& registry);

}  // namespace mg::mcp
