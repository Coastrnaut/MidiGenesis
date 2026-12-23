// Outbound summary (MG-2528): see the header. Names and counts only.
#include "midigenesis/ai/outbound_summary.h"

#include "midigenesis/ai/privacy.h"

namespace mg::ai {

OutboundSummary outboundSummary(const StructuredRequest& req) {
    OutboundSummary s;
    auto add = [&](const char* name, std::size_t count) {
        if (count > 0) s.fields.push_back({name, static_cast<int>(count)});
    };
    std::size_t calls = 0, results = 0;
    for (const auto& t : req.turns) {
        calls += t.toolCalls.size();
        results += t.toolResults.size();
    }
    add("system", req.system.empty() ? 0u : 1u);
    add("turns", req.turns.size());
    add("earlier_tool_calls", calls);
    add("tool_results", results);
    add("tools", req.tools.size());
    add("output_limit", req.maxTokens > 0 ? static_cast<std::size_t>(req.maxTokens) : 0u);
    add("reasoning", req.reasoning.empty() ? 0u : 1u);
    add("response_format", req.outputSchema ? 1u : 0u);
    add("grammar", req.grammar ? 1u : 0u);
    for (const auto& t : req.tools) s.tools.push_back(redactText(t.name, PrivacyPolicy{}));
    return s;
}

std::string outboundSummaryText(const OutboundSummary& s) {
    std::string out;
    auto part = [&](const std::string& text) { out += (out.empty() ? "" : "; ") + text; };
    auto many = [](int n, const std::string& one, const std::string& more) { return std::to_string(n) + " " + (n == 1 ? one : more); };
    for (const auto& f : s.fields) {
        if (f.name == "system") part("instructions for the model");
        else if (f.name == "turns") part(many(f.count, "message", "messages"));
        else if (f.name == "earlier_tool_calls") part(many(f.count, "earlier tool call", "earlier tool calls"));
        else if (f.name == "tool_results") part(many(f.count, "tool answer", "tool answers"));
        else if (f.name == "output_limit") part("a limit of " + std::to_string(f.count) + " output tokens");
        else if (f.name == "reasoning") part("a reasoning setting");
        else if (f.name == "response_format") part("the form the answer must have");
        else if (f.name == "grammar") part("the grammar the answer must follow");
    }
    if (s.tools.empty()) {
        part("no tools");
    } else {
        std::string names;
        for (const auto& t : s.tools) names += (names.empty() ? "" : ", ") + t;
        part("the names and descriptions of " + many(static_cast<int>(s.tools.size()), "tool", "tools") + " (" + names +
             "), and later in this job what the called tools answer about the song");
    }
    return out;
}

Json outboundSummaryToJson(const OutboundSummary& s) {
    JsonObject fields;
    for (const auto& f : s.fields) fields[f.name] = Json(f.count);
    JsonArray tools;
    for (const auto& t : s.tools) tools.push_back(Json(t));
    return Json(JsonObject{{"fields", Json(std::move(fields))}, {"tools", Json(std::move(tools))}});
}

std::string outboundEveryPartText() {
    return "instructions for the model; your messages and the model's earlier answers; the names and descriptions of tools; the model's "
           "tool calls and what the tools answer about the song; the limit of output tokens; a reasoning setting; the form or grammar the "
           "answer must have";
}

}  // namespace mg::ai
