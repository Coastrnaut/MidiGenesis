// MG-196 MCP permissions (see header and specs/196-mg-196-mcp-permissions/contracts/permissions.md).
#include "midigenesis/mcp/permissions.h"

#include <algorithm>
#include <utility>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "tools/tool_support.h"

namespace mg::mcp {

namespace {

bool inClosedSet(std::string_view c) {
    const auto& s = capabilitySet();
    return std::find(s.begin(), s.end(), c) != s.end();
}

Json strings(const std::vector<std::string>& v) {
    JsonArray a;
    for (const auto& s : v) a.emplace_back(s);
    return Json(std::move(a));
}

}  // namespace

const std::vector<std::string>& defaultGrants() {
    static const std::vector<std::string> v{"audit.read", "catalog.read", "mgl.read", "score.read", "workspace.session"};
    return v;
}

const std::vector<std::string>& launchGrantable() {
    static const std::vector<std::string> v{"candidate.write", "export.render"};
    return v;
}

PermissionPolicy::PermissionPolicy() : granted_(defaultGrants().begin(), defaultGrants().end()) {}

Status PermissionPolicy::grantFromLaunch(std::string_view capability) {
    if (!inClosedSet(capability))
        return Status::fail("mcp.permission.unknown_capability", "unknown capability; grantable: candidate.write, export.render");
    const auto& g = launchGrantable();
    if (std::find(g.begin(), g.end(), capability) == g.end() && !granted(capability))
        return Status::fail("mcp.permission.not_grantable", "this capability cannot be granted on the command line");
    granted_.emplace(capability);
    return okStatus();
}

Status PermissionPolicy::grant(std::string_view capability) {
    if (!inClosedSet(capability)) return Status::fail("mcp.permission.unknown_capability", "unknown capability");
    granted_.emplace(capability);
    return okStatus();
}

void PermissionPolicy::revoke(std::string_view capability) {
    auto it = granted_.find(capability);
    if (it != granted_.end()) granted_.erase(it);
}

bool PermissionPolicy::granted(std::string_view capability) const { return granted_.find(capability) != granted_.end(); }

std::vector<std::string> PermissionPolicy::grants() const { return {granted_.begin(), granted_.end()}; }

std::vector<std::string> PermissionPolicy::missing(const std::vector<std::string>& capabilities,
                                                   const std::set<std::string, std::less<>>* restriction) const {
    std::vector<std::string> out;
    for (const auto& c : capabilities)
        if (!granted(c) || (restriction && !restriction->count(c))) out.push_back(c);
    std::sort(out.begin(), out.end());
    return out;
}

void AuditLog::record(AuditEntry e) {
    e.seq = next_++;
    if (e.tool.size() > 64) e.tool.resize(64);
    if (entries_.size() >= capacity_) entries_.pop_front();
    entries_.push_back(std::move(e));
}

Json AuditLog::toJson(std::size_t lastN) const {
    JsonArray a;
    const std::size_t n = std::min(lastN, entries_.size());
    for (std::size_t i = entries_.size() - n; i < entries_.size(); ++i) {
        const auto& e = entries_[i];
        Json j = Json::object();
        j["seq"] = Json(static_cast<std::int64_t>(e.seq));
        j["tool"] = Json(e.tool);
        j["side_effect"] = Json(e.sideEffect);
        j["capabilities"] = strings(e.capabilities);
        j["decision"] = Json(e.decision);
        j["outcome"] = Json(e.outcome);
        j["duration_ms"] = Json(e.durationMs);
        a.push_back(std::move(j));
    }
    return Json(std::move(a));
}

namespace {

ToolOutcome status(const Json& args, ToolContext& ctx) {
    if (!ctx.permissions || !ctx.audit)
        return support::fail("mcp.permission.unavailable", "permission status is only available through the MCP server");
    Json r = Json::object();
    const auto granted = ctx.permissions->grants();
    r["granted"] = strings(granted);
    std::vector<std::string> notGranted;
    for (const auto& c : capabilitySet())
        if (!ctx.permissions->granted(c)) notGranted.push_back(c);
    r["not_granted"] = strings(notGranted);
    r["launch_grantable"] = strings(launchGrantable());
    const std::string sid = args["session_id"].asString("");
    if (!sid.empty()) {
        if (!ctx.workspace) return support::fail("mcp.workspace.unavailable", "workspace sessions are not available in this server");
        Session* s = ctx.workspace->session(sid);
        if (!s) return support::fail("mcp.workspace.unknown_session", "unknown or closed session");
        if (s->restriction) r["session_restriction"] = strings({s->restriction->begin(), s->restriction->end()});
    }
    r["audit"] = ctx.audit->toJson(static_cast<std::size_t>(args["audit_limit"].asInt(20)));
    r["audit_total"] = Json(static_cast<std::int64_t>(ctx.audit->total()));
    r["audit_capacity"] = Json(static_cast<std::int64_t>(ctx.audit->capacity()));
    return support::ok(std::move(r));
}

}  // namespace

void registerPermissionTools(ToolRegistry& r) {
    using namespace support;
    Json out = parse(R"J({"type":"object","required":["granted","not_granted","launch_grantable","audit","audit_total","audit_capacity"],"properties":{
        "granted":{"type":"array","items":{"type":"string"}},"not_granted":{"type":"array","items":{"type":"string"}},
        "launch_grantable":{"type":"array","items":{"type":"string"}},
        "session_restriction":{"type":"array","items":{"type":"string"},"description":"capabilities the session is restricted to"},
        "audit":{"type":"array","maxItems":100,"items":{"type":"object","required":["seq","tool","side_effect","capabilities","decision","outcome","duration_ms"],
          "properties":{"seq":{"type":"integer","minimum":1},"tool":{"type":"string"},"side_effect":{"type":"string"},
          "capabilities":{"type":"array","items":{"type":"string"}},"decision":{"type":"string","enum":["allowed","denied","unknown_tool","throttled"]},
          "outcome":{"type":"string","enum":["ok","error","not_run"]},"duration_ms":{"type":"integer","minimum":0}}}},
        "audit_total":{"type":"integer","minimum":0},"audit_capacity":{"type":"integer","minimum":1}}})J");
    Json sid = parse(kSessionIdSchema);
    sid["description"] = Json("optional session whose restriction to report");
    addTool(r, "permissions.status", "Show granted capabilities and recent calls",
            "Lists the capabilities granted to this server (and the restriction of a session, when given), the capabilities "
            "that are not granted and those the user can grant when starting the server (--grant candidate.write, --grant "
            "export.render), plus a bounded audit of recent tool calls: tool, class, capabilities, decision, outcome and "
            "duration. Arguments and results are never recorded.",
            objectSchema({{"session_id", sid}, {"audit_limit", intSchema(0, 100, "number of most recent audit entries (default 20)")}}, {}),
            std::move(out), {"audit.read"}, SideEffect::ReadOnly, status);
}

}  // namespace mg::mcp
