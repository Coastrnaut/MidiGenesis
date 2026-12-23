#pragma once
// MG-2534 (extends MG-489): every provider route the product builds, with its transport and the two independent
// refusals of a tool that was not offered: the isolation layer (isolateResponse) and the dispatch or ingestion step.
// Routes that carry no model answer (the model listing and the local detection) say so. Every LiveRoute and SendRoute
// value maps to a row; missingRoutes() names any that does not. Qt-free, no I/O.
#include <string>
#include <vector>

#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/send_report.h"

namespace mg::ai {

struct ProviderRouteRow {
    std::string route;          // claude_messages | claude_batch | claude_models | local_server | local_detect | claude_cli | mcp_role_tools
    std::string transport;      // guarded_http | cli_process | mcp_stdio
    bool carriesAnswers = true; // false: no model answer reaches the product on this route (nothing to refuse)
    bool isolationLayer = true; // isolateResponse runs on every answer (factory, batch send or ingestion)
    std::string dispatchLayer;  // tool_loop | ingest_tool_run | ingest_role_result | none (no answers)
    bool redirectSurface = false;  // true exactly for guarded_http
};

const std::vector<ProviderRouteRow>& providerRouteTable();
// The table rows a live route or a send route is carried by.
std::vector<std::string> routesOf(LiveRoute r);
std::vector<std::string> routesOf(SendRoute r);
// Every value of LiveRoute and SendRoute, in declaration order (the check compares their count with the headers).
const std::vector<LiveRoute>& allLiveRoutes();
const std::vector<SendRoute>& allSendRoutes();
// "live:<name>" / "send:<n>" for each value without a row; empty when the table is complete.
std::vector<std::string> missingRoutes();

}  // namespace mg::ai
