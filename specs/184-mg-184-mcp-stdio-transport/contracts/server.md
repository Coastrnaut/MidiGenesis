# Contract: `midigenesis/mcp/server.h` and `midigenesis_mcp` (MG-184)

```cpp
namespace mg::mcp {
inline constexpr const char* kServerName = "midigenesis";
inline constexpr const char* kServerTitle = "MidiGenesis musical tools";
std::string serverVersion();                       // MIDIGENESIS_VERSION
enum class LogLevel { Error, Warning, Info, Debug };
struct ServerOptions { std::chrono::milliseconds toolBudget{10000}; LogLevel logLevel = LogLevel::Warning;
                       std::function<void(LogLevel, const std::string&)> log; WorkspaceSessions* workspace = nullptr; };
class McpServer {
public:
    explicit McpServer(ToolRegistry registry, ServerOptions options = {});
    std::optional<std::string> handleLine(std::string_view line);   // nullopt for notifications
    std::optional<Json> handle(const Json& message);
    bool legacyInitialized() const;
    const ToolRegistry& registry() const;
    std::size_t requestsHandled() const;
};
}
```

Methods: `initialize` (legacy; second call → `-32600`), `notifications/initialized`, `notifications/cancelled` (ignored, calls
are synchronous), `ping` (always), `server/discover` (modern only, else `-32601` after initialize), `tools/list` (single page;
non-empty `cursor` → `-32602`), `tools/call`. Anything else → `-32601`. Version selection per `docs/mcp/protocol.md`.

Executable: `midigenesis_mcp [--verbose|--quiet] [--root DIR]... | --version | --help`. Exit 0 at stdin EOF or closed stdout;
exit 2 on unknown arguments (usage on stderr, nothing on stdout).
