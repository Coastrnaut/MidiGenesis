#pragma once
// MG-1211: the parent run's side of the tool bridge. BridgeHost answers the bridge's pipe messages (list / call /
// refused, contract specs/1210-mg-1210-bridge-mcp-server/contracts/pipe-protocol.md) with the cell's own ClientTool
// handlers and the API tool loop's per-call rules (src/ai/provider/toolloop.cpp, MG-174/494/1145): the same schema
// check and message, invalid-input limit, clipping or byte bound, event notes and journal hooks. The bridge cannot see
// CLI turns, so the per-turn call limit becomes a whole-loop cap (clamp(maxIterations,1,32) x maxToolCallsPerTurn), a
// recorded divergence. Locks and staging live in the handlers. Contract: specs/1211-mg-1211-bridge-host/contracts/host.md.
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "bridge_protocol.h"
#include "midigenesis/ai/toolloop.h"

namespace mg::clibridge {

class BridgeHost {
public:
    BridgeHost(std::vector<ai::ClientTool> tools, const ai::ToolLoopOptions& opts);
    // One pipe message in, one answer out (never throws).
    Json handle(const Json& message);

    int callCap() const { return cap_; }
    bool stopped() const { return failure_.has_value(); }
    const std::optional<ai::ProviderFailure>& failure() const { return failure_; }
    const std::vector<ai::ToolLoopEvent>& log() const { return log_; }
    const std::vector<std::string>& toolsCalled() const { return called_; }
    const std::string& correlationId() const { return correlationId_; }
    int calls() const { return calls_; }
    int toolCallsExecuted() const { return executed_; }
    int replayedToolResults() const { return replayed_; }
    int invalidInputs() const { return invalid_; }
    const std::vector<ai::ClientTool>& tools() const { return tools_; }

private:
    Json handleCall(const Json& message);
    Json stop(ai::FailureKind kind, const std::string& code, const std::string& message);
    std::vector<ai::ClientTool> tools_;
    std::map<std::string, std::size_t> byName_;
    ai::ToolLoopOptions opts_;
    std::string correlationId_;
    int cap_ = 0;
    int calls_ = 0;
    int executed_ = 0;
    int replayed_ = 0;
    int invalid_ = 0;
    std::optional<ai::ProviderFailure> failure_;
    std::vector<ai::ToolLoopEvent> log_;
    std::vector<std::string> called_;
};

// Answers of the host for errors outside the tool rules.
Json bridgeError(const std::string& code, const std::string& message);

// The host on a local socket: one bridge connection, served while the runner pumps poll(). Defined in bridge_host.cpp
// so this header needs no Qt include. Never opens a network connection.
class BridgeHostServer {
public:
    explicit BridgeHostServer(BridgeHost& host);
    ~BridgeHostServer();
    BridgeHostServer(const BridgeHostServer&) = delete;
    BridgeHostServer& operator=(const BridgeHostServer&) = delete;
    // Listens on a fresh unique name ("mgcell-<uuid>"); false when the socket could not be created.
    bool listen();
    const std::string& name() const;
    // Accepts the first connection, answers every complete line, closes extra connections; waits up to `ms`.
    // Returns false once the served connection has closed (or never can). MG-5342: a line over 1 MiB, whole or not yet
    // ended, gets one refusal; after it nothing is answered, and the connection is ended one second later at a poll.
    bool poll(int ms);
    // MG-4433: asked for every complete, parsed line before it is answered; true holds the line (first in the buffer,
    // unanswered, asked again at the next poll). A line that does not parse or is too long is never held. Unset: nothing
    // is held. A held line is dropped unanswered when the connection closes.
    void setHold(std::function<bool(const Json& message)> hold);
    // Lines held at least once.
    int callsHeld() const;
    bool connected() const;
    int extraConnectionsRefused() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace mg::clibridge
