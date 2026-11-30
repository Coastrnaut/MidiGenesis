# Contract: `midigenesis/mcp/protocol.h` (MG-182)

Namespace `mg::mcp`, library `mg_mcp` (toolservice layer, links `mg_core` only; no Qt, no sockets, no process launches).

```cpp
inline constexpr const char* kModernRevision = "2026-07-28";
inline constexpr const char* kLegacyRevision = "2025-11-25";
const std::vector<std::string>& supportedRevisions();      // {"2026-07-28", "2025-11-25"}
bool isModernRevision(std::string_view);                    // == kModernRevision
inline constexpr std::size_t kMaxEchoedRevisionBytes = 64;

// _meta keys (2026-07-28 base protocol)
inline constexpr const char* kMetaProtocolVersion   = "io.modelcontextprotocol/protocolVersion";
inline constexpr const char* kMetaClientCapabilities = "io.modelcontextprotocol/clientCapabilities";
inline constexpr const char* kMetaClientInfo        = "io.modelcontextprotocol/clientInfo";
inline constexpr const char* kMetaServerInfo        = "io.modelcontextprotocol/serverInfo";

namespace code { ParseError=-32700, InvalidRequest=-32600, MethodNotFound=-32601, InvalidParams=-32602,
                 InternalError=-32603, UnsupportedProtocolVersion=-32022 }
bool isAllowedErrorCode(int);                                // exactly the six codes above

struct ProtocolError { int code; std::string message; Json data; /* null = absent */ };
enum class MessageKind { Request, Notification };
struct Message { MessageKind kind; Json id; std::string method; Json params; /* object or null */ };
struct Envelope { std::optional<Message> message; std::optional<ProtocolError> error; Json id; };

Envelope classifyMessage(const Json& value);                 // structural JSON-RPC 2.0 + MCP id rules
Envelope parseMessageLine(std::string_view line);            // bounded parse (depth 64, 1 MiB) + classify

struct VersionDecision { enum class Kind { Modern, NoMeta, Error } kind; std::string revision; std::optional<ProtocolError> error; };
VersionDecision selectModernVersion(const Json& params);

struct LegacyDecision { std::string revision; std::optional<ProtocolError> error; };
LegacyDecision negotiateLegacyVersion(const Json& initializeParams);

ProtocolError unsupportedRevisionError(const Json& requested);
ProtocolError missingMetadataError(std::string_view what);
Json errorResponse(const Json& id, const ProtocolError& e);  // {"jsonrpc":"2.0","id":id,"error":{...}}
Json resultResponse(const Json& id, Json result);            // {"jsonrpc":"2.0","id":id,"result":result}
```

Envelope rules: non-object or array → -32600 (id null); `jsonrpc` != "2.0" → -32600; `id` present but null/bool/double/
array/object → -32600 (id null); `method` missing/non-string → -32600 (a message with `result`/`error` and no `method` is a
client response, refused with -32600 because the server sends no requests); `params` present but not object → -32602 (or
-32600 for notifications, no response sent); unparseable text → -32700 (id null).
