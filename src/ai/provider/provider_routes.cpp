// MG-2534: provider route table (see include/midigenesis/ai/provider_routes.h).
#include "midigenesis/ai/provider_routes.h"

#include <algorithm>

namespace mg::ai {

const std::vector<ProviderRouteRow>& providerRouteTable() {
    static const std::vector<ProviderRouteRow> rows = {
        {"claude_messages", "guarded_http", true, true, "tool_loop", true},        // src/qt/claude.cpp
        {"claude_batch", "guarded_http", true, true, "ingest_role_result", true},  // src/qt/claude_batch.cpp, batch_send.cpp
        {"claude_models", "guarded_http", false, false, "none", true},             // src/qt/claude_connect_service.cpp
        {"local_server", "guarded_http", true, true, "tool_loop", true},           // src/qt/localserver.cpp (LM Studio, compatible)
        {"local_detect", "guarded_http", false, false, "none", true},              // src/qt/local_detect.cpp
        {"claude_cli", "cli_process", true, true, "ingest_role_result", false},    // Claude Code CLI headless route
        {"mcp_role_tools", "mcp_stdio", true, true, "ingest_tool_run", false},     // MCP role tools (staged proposals)
    };
    return rows;
}

std::vector<std::string> routesOf(LiveRoute r) {
    switch (r) {
        case LiveRoute::ClaudeCli: return {"claude_cli"};
        case LiveRoute::ClaudeApi: return {"claude_messages", "claude_batch", "claude_models"};
        case LiveRoute::CompatibleHttps: return {"local_server"};
        case LiveRoute::LocalHttp: return {"local_server", "local_detect"};
    }
    return {};
}

std::vector<std::string> routesOf(SendRoute r) {
    switch (r) {
        case SendRoute::ClaudeApi: return {"claude_messages", "claude_batch"};
        case SendRoute::LocalServer: return {"local_server"};
        case SendRoute::ClaudeCode: return {"claude_cli"};
    }
    return {};
}

const std::vector<LiveRoute>& allLiveRoutes() {
    static const std::vector<LiveRoute> v = {LiveRoute::ClaudeCli, LiveRoute::ClaudeApi, LiveRoute::CompatibleHttps, LiveRoute::LocalHttp};
    return v;
}
const std::vector<SendRoute>& allSendRoutes() {
    static const std::vector<SendRoute> v = {SendRoute::ClaudeApi, SendRoute::LocalServer, SendRoute::ClaudeCode};
    return v;
}

std::vector<std::string> missingRoutes() {
    const auto& t = providerRouteTable();
    const auto known = [&t](const std::vector<std::string>& names) {
        if (names.empty()) return false;
        for (const auto& n : names)
            if (std::none_of(t.begin(), t.end(), [&n](const ProviderRouteRow& r) { return r.route == n; })) return false;
        return true;
    };
    std::vector<std::string> out;
    for (auto r : allLiveRoutes())
        if (!known(routesOf(r))) out.push_back("live:" + liveRouteName(r));
    for (auto r : allSendRoutes())
        if (!known(routesOf(r))) out.push_back("send:" + std::to_string(static_cast<int>(r)));
    return out;
}

}  // namespace mg::ai
