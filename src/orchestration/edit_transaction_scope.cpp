// Transaction scope of concurrent edits (MG-2471). See the header.
#include "midigenesis/orchestration/edit_transaction_scope.h"

namespace mg::orch {
namespace {

Json personStale() {
    Json s = Json::object();
    s["code"] = "ws.service.stale";
    s["stored"] = false;
    s["retried"] = false;
    s["rebased"] = false;
    return s;
}

Json surface(const char* name, const char* actor, std::vector<const char*> units, const char* writes, Json stale) {
    Json s = Json::object();
    s["name"] = name;
    s["actor"] = actor;
    Json u = Json::array();
    for (const char* x : units) u.push(x);
    s["unit"] = u;
    s["serialization"] = "single_writer_head_recheck";
    s["writes"] = writes;
    s["stale"] = std::move(stale);
    return s;
}

Json batchRule() {
    Json b = Json::object();
    b["snapshot"] = "immutable_base";
    b["writer"] = "single";
    b["order"] = "plan";
    b["on_base_moved"] = "no_merged_draft_candidates_kept";
    return b;
}

}  // namespace

Json editTransactionScope() {
    Json doc = Json::object();
    doc["schema"] = kEditTransactionScopeSchema;
    Json surfaces = Json::array();
    surfaces.push(surface("gui", "user", {"change_request", "change_sequence"}, "any_branch", personStale()));
    surfaces.push(surface("cli", "user_cli", {"change_request", "change_sequence"}, "any_branch", personStale()));
    surfaces.push(surface("mcp", "agent:<role>", {"change_request", "change_sequence"}, "draft_only", personStale()));
    Json batchStale = Json::object();
    batchStale["code"] = "base_moved";
    batchStale["merged_draft"] = false;
    batchStale["candidates_kept"] = true;
    surfaces.push(surface("agent_batch", "agent:<role>", {"candidate_save"}, "draft_only", std::move(batchStale)));
    doc["surfaces"] = std::move(surfaces);
    doc["batch"] = batchRule();
    return doc;
}

std::vector<std::string> checkScopeStatement(const Json& doc) {
    std::vector<std::string> out;
    const Json want = editTransactionScope();
    if (!doc.isObject() || doc["schema"] != want["schema"]) out.emplace_back("schema");
    const Json& got = doc.isObject() ? doc["surfaces"] : doc;
    const auto& ws = want["surfaces"].asArray();
    if (!got.isArray() || got.size() != ws.size()) out.emplace_back("surfaces");
    for (std::size_t i = 0; i < ws.size(); ++i) {
        const std::string name = ws[i]["name"].asString();
        const Json* g = nullptr;
        if (got.isArray())
            for (const auto& s : got.asArray())
                if (s.isObject() && s["name"].asString() == name) g = &s;
        if (!g) {
            out.push_back(name);
            continue;
        }
        if (got.isArray() && i < got.size() && got.asArray()[i]["name"].asString() != name) out.push_back(name + ".order");
        for (const auto& [field, value] : ws[i].asObject())
            if (field != "name" && (*g)[field] != value) out.push_back(name + "." + field);
    }
    const Json& gb = doc.isObject() ? doc["batch"] : doc;
    for (const auto& [field, value] : want["batch"].asObject())
        if (!gb.isObject() || gb[field] != value) out.push_back("batch." + field);
    return out;
}

}  // namespace mg::orch
