#pragma once
// MCP protocol pin (MG-182). Contract: specs/182-mg-182-mcp-protocol-research/contracts/protocol.md; research record and
// compatibility matrix: docs/lab/reference/mcp/protocol.md. Dual-era server: modern revision 2026-07-28 (per-request _meta version,
// server/discover) and legacy revision 2025-11-25 (initialize handshake). stdio newline-delimited JSON-RPC 2.0 only.
// Toolservice layer (ADR 0005): links mg_core only; no Qt, no sockets, no process launches.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::mcp {

inline constexpr const char* kModernRevision = "2026-07-28";
inline constexpr const char* kLegacyRevision = "2025-11-25";
// Newest first. The single product definition of the supported revisions (mirrored in docs/mcp/README.md and docs/lab/reference/mcp/protocol.md).
const std::vector<std::string>& supportedRevisions();
bool isModernRevision(std::string_view revision);
inline constexpr std::size_t kMaxEchoedRevisionBytes = 64;
inline constexpr std::size_t kMaxMessageBytes = 1024u * 1024u;  // one stdio line
inline constexpr int kMaxMessageDepth = 64;

// Reserved _meta keys of the 2026-07-28 base protocol.
inline constexpr const char* kMetaProtocolVersion = "io.modelcontextprotocol/protocolVersion";
inline constexpr const char* kMetaClientCapabilities = "io.modelcontextprotocol/clientCapabilities";
inline constexpr const char* kMetaClientInfo = "io.modelcontextprotocol/clientInfo";
inline constexpr const char* kMetaServerInfo = "io.modelcontextprotocol/serverInfo";

namespace code {
inline constexpr int ParseError = -32700;
inline constexpr int InvalidRequest = -32600;
inline constexpr int MethodNotFound = -32601;
inline constexpr int InvalidParams = -32602;
inline constexpr int InternalError = -32603;
inline constexpr int UnsupportedProtocolVersion = -32022;
}  // namespace code
// Exactly the six codes above; legacy -32000..-32019, -32002, -32042 and other MCP-reserved codes are never emitted.
bool isAllowedErrorCode(int c);

struct ProtocolError {
    int code = code::InternalError;
    std::string message;
    Json data;  // null = absent
};

enum class MessageKind { Request, Notification };
struct Message {
    MessageKind kind = MessageKind::Request;
    Json id;  // string or integer (requests); null for notifications
    std::string method;
    Json params;  // object or null (absent)
};
struct Envelope {
    std::optional<Message> message;
    std::optional<ProtocolError> error;
    Json id;  // the request id when it could be read, else null
    bool respond = true;  // false: an invalid notification (no response may be sent)
};

Envelope classifyMessage(const Json& value);
Envelope parseMessageLine(std::string_view line);

struct VersionDecision {
    enum class Kind { Modern, NoMeta, Error };
    Kind kind = Kind::NoMeta;
    std::string revision;
    std::optional<ProtocolError> error;
};
// Modern per-request selection from params._meta (params may be null).
VersionDecision selectModernVersion(const Json& params);

struct LegacyDecision {
    std::string revision;  // kLegacyRevision when valid
    std::optional<ProtocolError> error;
};
// Legacy `initialize` negotiation: echoes a supported legacy revision, otherwise offers the newest legacy revision.
LegacyDecision negotiateLegacyVersion(const Json& initializeParams);

ProtocolError unsupportedRevisionError(const Json& requested);
ProtocolError missingMetadataError(std::string_view what);
Json errorResponse(const Json& id, const ProtocolError& e);
Json resultResponse(const Json& id, Json result);

}  // namespace mg::mcp
