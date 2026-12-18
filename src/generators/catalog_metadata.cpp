// MG-3611 / MG-3617 catalogue metadata (see catalog_metadata.h).
#include "midigenesis/generators/catalog_metadata.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/performance_edit.h"

namespace mg::gen {

namespace {
bool listed(const std::vector<std::string>& ids, const std::string& id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}
}  // namespace

std::string catalogClass(const std::string& id) {
    if (editorFor(id)) return "profile";
    if (listed(policyActionIds(), id)) return "action";
    if (listed(policySelectorIds(), id)) return "selector";
    return "other";
}

#include "catalog_units.inc"

std::string paramUnit(const std::string& strategyId, const std::string& paramName) {
    const auto& byId = unitOverrides();
    if (auto it = byId.find(strategyId + "." + paramName); it != byId.end()) return it->second;
    const auto& byName = unitsByName();
    if (auto it = byName.find(paramName); it != byName.end()) return it->second;
    return "unspecified";
}

std::set<std::string> declaredControlEffects(const std::string& strategyId, const std::string& paramName) {
    std::set<std::string> out;
    const auto& map = controlEffectsByParam();
    const auto it = map.find(strategyId + "." + paramName);
    if (it == map.end()) return out;
    std::istringstream words(it->second);
    for (std::string w; words >> w;) out.insert(w);
    return out;
}

Json catalogMetadata(const GeneratorRegistry& registry) {
    auto all = registry.list(true);
    std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
    JsonArray entries;
    for (const auto& s : all) {
        JsonArray roles;
        for (const auto r : s.roles) roles.emplace_back(roleName(r));
        JsonArray params;
        for (const auto& p : s.params) {
            Json o = JsonObject{{"name", p.name}, {"unit", paramUnit(s.id, p.name)}, {"min", p.min}, {"max", p.max},
                         {"default", p.def}, {"integer", p.integer}, {"opt_in", p.optIn}, {"truncated", p.truncated}};
            if (const auto fx = declaredControlEffects(s.id, p.name); !fx.empty()) {
                JsonArray a;
                for (const auto& f : fx) a.emplace_back(f);
                o["control_effects"] = Json(std::move(a));
            }
            params.emplace_back(std::move(o));
        }
        Json profile = nullptr;
        if (const auto* e = editorFor(s.id)) {
            JsonArray fields;
            std::string f = e->fields;
            for (std::size_t i = 0; i < f.size();) {
                const auto j = std::min(f.find(' ', i), f.size());
                if (j > i) fields.emplace_back(f.substr(i, j - i));
                i = j + 1;
            }
            const bool attackMotion = std::find(fields.begin(), fields.end(), Json("start")) != fields.end();
            profile = JsonObject{{"fields", std::move(fields)}, {"effect", e->effect}, {"constraint", e->constraint},
                                 {"adapter", editorSource(s.id)}, {"percussion_only", percussionEditor(s.id)},
                                 {"attack_motion", attackMotion}};
        }
        const auto under = s.id.find('_');
        entries.emplace_back(JsonObject{
            {"id", s.id}, {"name", s.name}, {"version", s.version}, {"category", s.category},
            {"prefix", under == std::string::npos ? s.id : s.id.substr(0, under)}, {"roles", std::move(roles)},
            {"enabled", registry.enabled(s.id)}, {"seed_policy", seedPolicyName(s.seedPolicy)}, {"sustained", s.sustained},
            {"params", std::move(params)}, {"class", catalogClass(s.id)},
            {"surfaces", JsonObject{{"generator", true}, {"profile", std::move(profile)},
                                    {"policy_selector", listed(policySelectorIds(), s.id)},
                                    {"policy_action", listed(policyActionIds(), s.id)}}}});
    }
    const auto count = static_cast<std::int64_t>(entries.size());
    return JsonObject{{"schema", kCatalogMetadataSchema}, {"schema_version", kCatalogMetadataSchemaVersion},
                      {"unknown_fields", "ignore"}, {"count", count}, {"entries", std::move(entries)}};
}

namespace {
CatalogCensus census(const std::vector<std::pair<std::string, bool>>& registered, const std::vector<std::string>& historical) {
    CatalogCensus c;
    c.registered = registered.size();
    c.historical = historical.size();
    std::set<std::string> now, before, dup;
    for (const auto& [id, enabled] : registered) {
        if (!now.insert(id).second) dup.insert(id);
        if (!enabled) c.disabled.push_back(id);
    }
    for (const auto& id : historical)
        if (!before.insert(id).second) dup.insert(id);
    for (const auto& id : now)
        if (!before.contains(id)) c.added.push_back(id);
    for (const auto& id : before)
        if (!now.contains(id)) c.removed.push_back(id);
    c.duplicates.assign(dup.begin(), dup.end());
    std::sort(c.disabled.begin(), c.disabled.end());
    return c;
}
}  // namespace

CatalogCensus censusAgainst(const GeneratorRegistry& registry, const std::vector<std::string>& historicalIds) {
    std::vector<std::pair<std::string, bool>> rows;
    for (const auto& s : registry.list(true)) rows.emplace_back(s.id, registry.enabled(s.id));
    return census(rows, historicalIds);
}

CatalogCensus censusOfSnapshot(const Json& snapshot, const std::vector<std::string>& historicalIds) {
    std::vector<std::pair<std::string, bool>> rows;
    for (const auto& e : snapshot["entries"].asArray()) rows.emplace_back(e["id"].asString(), e["enabled"].asBool());
    return census(rows, historicalIds);
}

std::vector<CatalogChange> compareCatalogMetadata(const Json& accepted, const Json& candidate, const Json& migrations) {
    std::vector<CatalogChange> out;
    for (const auto* doc : {&accepted, &candidate})
        if (!doc->isObject() || (*doc)["schema"].asString() != kCatalogMetadataSchema || !(*doc)["entries"].isArray()) {
            out.push_back({"*", "", "schema", "not a catalogue metadata snapshot"});
            return out;
        }
    if (candidate["schema_version"].asInt() != accepted["schema_version"].asInt() ||
        candidate["schema_version"].asInt() != kCatalogMetadataSchemaVersion) {
        out.push_back({"*", "", "version", "schema_version " + candidate["schema_version"].dump() + " differs from " +
                                                accepted["schema_version"].dump() + " (reader " +
                                                std::to_string(kCatalogMetadataSchemaVersion) + ")"});
        return out;
    }
    std::set<std::string> declared;  // "id|param|kind"
    if (migrations.isArray())
        for (const auto& m : migrations.asArray())
            if (m.isObject() && !m["reason"].asString().empty())
                declared.insert(m["id"].asString() + "|" + m["param"].asString() + "|" + m["kind"].asString());
    auto flag = [&](const std::string& id, const std::string& param, const std::string& kind, std::string detail) {
        if (!declared.contains(id + "|" + param + "|" + kind)) out.push_back({id, param, kind, std::move(detail)});
    };
    std::map<std::string, Json> now;
    for (const auto& e : candidate["entries"].asArray()) now.emplace(e["id"].asString(), e);
    for (const auto& old : accepted["entries"].asArray()) {
        const auto id = old["id"].asString();
        const auto it = now.find(id);
        if (it == now.end()) {
            flag(id, "", "removed", "identity removed");
            continue;
        }
        const auto& cur = it->second;
        if (old["class"].asString() != cur["class"].asString())
            flag(id, "", "class", old["class"].asString() + " -> " + cur["class"].asString());
        for (const char* surface : {"policy_selector", "policy_action"})
            if (old["surfaces"][surface].asBool() && !cur["surfaces"][surface].asBool())
                flag(id, "", "surface", std::string(surface) + " lost");
        const auto& op = old["surfaces"]["profile"];
        const auto& cp = cur["surfaces"]["profile"];
        if (op.isObject() && (!cp.isObject() || op["fields"].dump() != cp["fields"].dump()))
            flag(id, "", "surface", "profile fields " + op["fields"].dump() + " -> " + (cp.isObject() ? cp["fields"].dump() : "none"));
        std::map<std::string, Json> params;
        for (const auto& p : cur["params"].asArray()) params.emplace(p["name"].asString(), p);
        for (const auto& p : old["params"].asArray()) {
            const auto name = p["name"].asString();
            const auto pit = params.find(name);
            if (pit == params.end()) {
                flag(id, name, "param_removed", "parameter removed");
                continue;
            }
            const auto& q = pit->second;
            if (p["unit"].asString() != q["unit"].asString())
                flag(id, name, "unit", p["unit"].asString() + " -> " + q["unit"].asString());
            if (p["min"].dump() != q["min"].dump() || p["max"].dump() != q["max"].dump())
                flag(id, name, "bounds", "[" + p["min"].dump() + "," + p["max"].dump() + "] -> [" + q["min"].dump() + "," + q["max"].dump() + "]");
            if (p["default"].dump() != q["default"].dump())
                flag(id, name, "default", p["default"].dump() + " -> " + q["default"].dump());
            if (p["integer"].asBool() != q["integer"].asBool())
                flag(id, name, "integer", p["integer"].dump() + " -> " + q["integer"].dump());
        }
    }
    return out;
}

std::string catalogueSha256(const GeneratorRegistry& registry) {
    std::string key;
    for (const auto& s : registry.list(true)) key += s.id + "@" + std::to_string(s.version) + ";";
    return sha256Hex(key);
}

}  // namespace mg::gen
