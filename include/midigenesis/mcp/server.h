#pragma once
// MCP stdio server core (MG-184). Contract: specs/184-mg-184-mcp-stdio-transport/contracts/server.md; protocol pin and
// compatibility matrix: docs/mcp/README.md. Transport-independent message handler: one JSON-RPC line in, at most one
// response line out (never a request). Dual-era: per-request `_meta` 2026-07-28 (stateless) and legacy 2025-11-25 after
// `initialize`. Diagnostics go to a log sink (stderr in the executable), never to the protocol stream.
// Toolservice layer: no Qt, no sockets, no process launches, no file access.
#include <chrono>
#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/quotas.h"
#include "midigenesis/mcp/tool_registry.h"

namespace mg::mcp {

inline constexpr const char* kServerName = "midigenesis";
inline constexpr const char* kServerTitle = "MidiGenesis musical tools";
std::string serverVersion();  // MIDIGENESIS_VERSION

enum class LogLevel { Error, Warning, Info, Debug };

struct ServerOptions {
    std::chrono::milliseconds toolBudget{10000};
    LogLevel logLevel = LogLevel::Warning;
    std::function<void(LogLevel, const std::string&)> log;  // null = silent
    WorkspaceSessions* workspace = nullptr;                  // MG-185
    // MG-331: song workspace the host binds for registerSongWorkspaceTools (song.*); the assistant acts as an agent
    // through the shared command contract and the workspace service, never through the database.
    ws::WorkspaceService* songWorkspace = nullptr;
    // MG-654: the target branch the person named when starting the host (midigenesis_ws_mcp --grant-merge BRANCH); only
    // then are song.merge / song.promote registered and project.mutate granted. Empty = no merge grant.
    std::optional<std::string> songMergeTarget;
    // MG-4036: called with each revision a song tool of this server wrote (song.propose's candidate, an applied merge or
    // promotion), right after the write succeeded; the song host covers it with the confirmation it started with.
    std::function<void(const std::string& revision)> songWritten;
    // MG-196 (replaces the MG-195 grantExport flag): capabilities granted to this server. Default: read only. The user adds
    // candidate.write / export.render at launch (midigenesis_mcp --grant CAP); export tools run only with export.render.
    PermissionPolicy permissions;
    std::size_t auditCapacity = AuditLog::kDefaultCapacity;
    // MG-199: tool-call quotas (argument size, server and per-session rate limits, per-session totals) and the monotonic clock
    // they use (null = std::chrono::steady_clock::now; tests inject a controllable clock).
    QuotaPolicy quotas;
    std::function<std::chrono::steady_clock::time_point()> clock;
    // MG-1711: tool names left out of tools/list; calls to them are still dispatched, so an ungranted call keeps its
    // permission refusal. Default empty (every registered tool is listed).
    std::set<std::string, std::less<>> unlistedTools;
    // MG-1713: the sentence a permission refusal for candidate.write ends with (how to grant it). Empty = the general
    // server's sentence (midigenesis_mcp --grant CAP); the song workspace host names --grant-propose instead.
    std::string permissionHint;
    // MG-4384: the host's check before a write to its song (midigenesis_ws_mcp: ws::recheckBeforeWrite). When set, it runs
    // before every tool of class candidate_write or project_mutation; a failure refuses the call with the check's
    // code and words and "Nothing was run.". songSaveState returns the last result (empty = saving works) for song.info.
    std::function<Status()> songWriteCheck;
    std::function<std::optional<Error>()> songSaveState;
    // MG-3028: whether the client has cancelled the running request with this id. Asked by song.compose_draft between two parts.
    std::function<bool(const Json& request)> cancelAsked;
};

// MG-4339: tools that look up MidiGenesis itself (metrics, engines, templates) and never a song. Every other tool counts as one that
// holds content of the song.
bool toolHoldsNoSong(std::string_view tool);

class McpServer {
public:
    explicit McpServer(ToolRegistry registry, ServerOptions options = {});
    // Handles one stdio line (without the newline). Returns the response line (no embedded newline) or nullopt for
    // notifications and invalid notifications.
    std::optional<std::string> handleLine(std::string_view line);
    std::optional<Json> handle(const Json& message);  // same, for an already parsed message
    bool legacyInitialized() const { return legacyRevision_.has_value(); }
    const std::optional<std::string>& legacyRevision() const { return legacyRevision_; }
    const ToolRegistry& registry() const { return registry_; }
    std::size_t requestsHandled() const { return handled_; }
    const AuditLog& audit() const { return audit_; }                 // MG-196
    const PermissionPolicy& permissions() const { return options_.permissions; }
    const QuotaTracker& quotas() const { return quotas_; }                // MG-199

private:
    Json dispatch(const Message& m, const std::string& revision, bool modern, std::optional<ProtocolError>& error);
    Json discoverResult() const;
    Json initializeResult(const std::string& revision) const;
    Json toolsCall(const Json& request, const Json& params, std::optional<ProtocolError>& error);
    // MG-4339: why the call isn't answered for private marks: the real code, or nothing. `sessionId` as the call gives it.
    std::optional<std::string> refusedAsPrivate(const Json& sessionId) const;
    void log(LogLevel level, const std::string& text) const;

    ToolRegistry registry_;
    ServerOptions options_;
    std::optional<std::string> legacyRevision_;
    bool legacyReady_ = false;
    std::size_t handled_ = 0;
    AuditLog audit_;
    QuotaTracker quotas_;
};

}  // namespace mg::mcp
