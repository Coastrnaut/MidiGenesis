// MG-3799: the send report of include/midigenesis/ai/send_report.h.
#include "midigenesis/ai/send_report.h"

#include <algorithm>

namespace mg::ai {

namespace {
constexpr const char* kNotCountedReason = "the Claude Code program makes its own connections";

const char* routeId(SendRoute r) {
    switch (r) {
        case SendRoute::ClaudeApi: return "claude_api";
        case SendRoute::LocalServer: return "local_server";
        case SendRoute::ClaudeCode: return "claude_code";
    }
    return "claude_api";
}

const char* routeTitle(SendRoute r) {
    switch (r) {
        case SendRoute::ClaudeApi: return "Claude API";
        case SendRoute::LocalServer: return "Local server";
        case SendRoute::ClaudeCode: return "Claude Code";
    }
    return "Claude API";
}

const char* bindId(BindCheck b) {
    switch (b) {
        case BindCheck::NotApplicable: return "not_applicable";
        case BindCheck::ThisComputer: return "this_computer";
        case BindCheck::NotThisComputer: return "not_this_computer";
    }
    return "not_applicable";
}

const char* bindText(BindCheck b) {
    switch (b) {
        case BindCheck::NotApplicable: return "address check does not apply";
        case BindCheck::ThisComputer: return "address used: this computer only";
        case BindCheck::NotThisComputer: return "address used: not this computer only";
    }
    return "address check does not apply";
}

std::string counted(std::uint64_t n, const std::string& noun) {
    return std::to_string(n) + " " + noun + (n == 1 ? "" : "s");
}
}  // namespace

void SendReport::add(const SendObservation& o) {
    if (!o.prepared && !o.tooLong && o.networkRequests == 0) return;
    std::lock_guard lock(m_);
    Route& r = routes_[o.route];
    if (o.prepared) {
        ModelCount& m = r.models[o.model];
        ++m.prepared;
        r.replacements += o.replacements;
    } else if (o.tooLong) {
        ++r.models[o.model].tooLong;
    }
    r.bind = std::max(r.bind, o.bind);
    if (o.route != SendRoute::ClaudeCode) r.networkRequests = r.networkRequests.value_or(0) + o.networkRequests;
}

Json SendReport::toJson() const {
    std::lock_guard lock(m_);
    Json routes = Json::array();
    for (const auto& [route, r] : routes_) {
        Json models = Json::array();
        for (const auto& [name, count] : r.models) {
            Json m = Json::object();
            m["model"] = name;
            m["prepared"] = count.prepared;
            m["too_long"] = count.tooLong;
            models.push(std::move(m));
        }
        Json j = Json::object();
        j["route"] = routeId(route);
        j["models"] = std::move(models);
        j["input_replacements"] = r.replacements;
        j["bind_check"] = bindId(r.bind);
        j["network_requests"] = r.networkRequests ? Json(*r.networkRequests) : Json();
        if (!r.networkRequests) j["network_requests_note"] = kNotCountedReason;
        routes.push(std::move(j));
    }
    Json out = Json::object();
    out["schema"] = kSendReportSchema;
    out["routes"] = std::move(routes);
    return out;
}

std::string SendReport::text() const {
    std::lock_guard lock(m_);
    if (routes_.empty()) return "No request has been prepared since the program started.";
    std::string out;
    for (const auto& [route, r] : routes_) {
        if (!out.empty()) out += "\n";
        out += std::string(routeTitle(route)) + ": " + counted(static_cast<std::uint64_t>(r.replacements), "text") +
               " replaced before sending; " + bindText(r.bind) + "; ";
        out += r.networkRequests ? counted(*r.networkRequests, "network request") + " started."
                                 : std::string("network requests not counted (") + kNotCountedReason + ").";
        std::string refused;  // MG-4314
        for (const auto& [name, count] : r.models)
            if (count.tooLong > 0)
                refused += (refused.empty() ? "" : ", ") + name + " " + counted(static_cast<std::uint64_t>(count.tooLong), "request");
        if (!refused.empty()) out += " Not sent because a text was too long: " + refused + ".";
    }
    return out;
}

}  // namespace mg::ai
