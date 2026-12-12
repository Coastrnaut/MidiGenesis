#pragma once
// MG-1210: the tool bridge, a per-loop stdio MCP server that a Claude Code CLI cell starts through --mcp-config. It lists
// exactly the cell's tools (fetched once from the parent's bridge host over a local pipe) and forwards every tools/call
// to that host; it refuses unlisted tools without forwarding their input and answers every other method "method not
// found". Its only I/O is its stdin/stdout and the one local pipe named on its command line: no file, process or network
// access. Contracts: specs/1210-mg-1210-bridge-mcp-server/contracts/{mcp-subset,pipe-protocol}.md.
#include <istream>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "bridge_protocol.h"

namespace mg::clibridge {

// The bridge's side of the pipe: one request, one answer. nullopt = the pipe is closed, silent or malformed (the bridge
// then ends; nothing is retried).
class BridgeLink {
public:
    virtual ~BridgeLink() = default;
    virtual std::optional<Json> request(const Json& message) = 0;
};

class McpBridgeServer {
public:
    explicit McpBridgeServer(BridgeLink& link) : link_(link) {}
    // Fetches the tool list once. False when the host did not answer a valid list (the bridge must not serve then).
    bool start();
    struct Reply {
        std::optional<std::string> line;  // the JSON-RPC answer to write (no trailing newline), if any
        bool end = false;                 // the bridge must exit after writing `line`
    };
    Reply handleLine(std::string_view line);
    const std::vector<Json>& tools() const { return tools_; }
    int forwardedCalls() const { return calls_; }

private:
    Reply result(const Json& id, Json result) const;
    Reply error(const Json& id, int code, const std::string& message, bool end = false) const;
    BridgeLink& link_;
    std::vector<Json> tools_;
    int calls_ = 0;
    bool ended_ = false;
};

// Production link: a QLocalSocket to the parent's bridge host (MG-1211). Defined in bridge_server.cpp so this header
// needs no Qt include.
std::unique_ptr<BridgeLink> connectLocalPipe(const std::string& pipeName, int waitMs = kBridgeCallWaitMs);

// Serves `in`/`out` until stdin closes or the server ends. Returns 0 on a normal end, 3 when the pipe could not be used.
int runToolBridge(BridgeLink& link, std::istream& in, std::ostream& out);
// Entry point for `<program> --pipe NAME` (test program cli_bridge_server; mg_real_run tool-bridge in MG-1215).
// Returns 2 on bad arguments.
int toolBridgeMain(int argc, char** argv);

}  // namespace mg::clibridge
