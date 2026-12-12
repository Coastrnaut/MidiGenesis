#pragma once
// Claude Code CLI tool bridge, shared pipe protocol (MG-1210 server side, MG-1211 host side, MG-1212 runner, MG-1213
// census). Contract: specs/1210-mg-1210-bridge-mcp-server/contracts/pipe-protocol.md. One JSON object per line over a
// local socket (named pipe on Windows, Unix socket elsewhere); never a network connection.
#include <cstddef>
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::clibridge {

inline constexpr std::size_t kBridgeLineBound = 1024 * 1024;  // bytes per line, both directions
inline constexpr int kBridgeCallWaitMs = 120000;              // the bridge waits this long for one host answer
inline constexpr const char* kBridgeServerName = "mgcell";    // MCP server name; the CLI names tools mcp__mgcell__<tool>
inline constexpr const char* kDefaultProtocolVersion = "2025-06-18";

// MCP protocol versions the bridge agrees to when the client asks for them.
inline bool acceptedProtocolVersion(std::string_view v) { return v == "2025-06-18" || v == "2025-03-26" || v == "2024-11-05"; }
// Correlation id of the n-th forwarded call (1-based): MCP tools/call carries no tool_use id.
inline std::string bridgeCallId(int n) { return "mcp-" + std::to_string(n); }
// The CLI's name for a bridge tool (used for --allowedTools and in its stream).
inline std::string cliToolName(std::string_view tool) { return std::string("mcp__") + kBridgeServerName + "__" + std::string(tool); }

// One tool as the host sends it and the bridge lists it: {"description","inputSchema","name"}.
inline Json toolDefinitionJson(const ai::ToolDefinition& d) {
    Json o = Json::object();
    o["name"] = d.name;
    o["description"] = d.description;
    o["inputSchema"] = d.inputSchema;
    return o;
}

}  // namespace mg::clibridge
