// MG-3687: the occurrence lock. See include/midigenesis/mgl/occurrence_lock.h.
#include "midigenesis/mgl/occurrence_lock.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_identity.h"
#include "midigenesis/mgl/occurrences.h"

namespace mg::chart {
namespace {
Result<Json> invalid(const std::string& message) { return Result<Json>::fail("chart.lock.invalid", message); }
bool isHex64(const Json& j) {
    if (!j.isString()) return false;
    const std::string v = j.asString();
    return v.size() == 64 && std::all_of(v.begin(), v.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}
}  // namespace

Result<Json> makeLock(const Json& sidecar, const std::string& sidecarText, const std::string& lead,
                      const std::vector<std::string>& hooks, const std::optional<LockAnchors>& anchors) {
    if (!sidecar.isObject() || sidecar["schema"].asString() != kOccurrencesSchema || !sidecar["rows"].isArray())
        return invalid("not an mg.export.occurrences/1 sidecar");
    std::map<std::string, std::string> laneOf;  // logical id -> lane
    std::set<std::string> lanes;
    for (const auto& r : sidecar["rows"].asArray()) {
        if (!r["lane"].isString()) return invalid("a sidecar row has no lane");
        lanes.insert(r["lane"].asString());
        if (r["logical_id"].isString()) laneOf[r["logical_id"].asString()] = r["lane"].asString();
    }
    if (lead.empty() || !lanes.count(lead)) return invalid("the lead lane '" + lead + "' is not in the sidecar");
    if (hooks.empty()) return invalid("a lock needs at least one hook");
        bool anyLane = false;
    Json link;
    if (anchors) {
        auto parsed = identityAnchorsFromJson(anchors->anchors);
        if (!parsed) return invalid("anchors: " + parsed.error().message);
        if (anchors->phrases.empty()) return invalid("an anchors link needs at least one phrase");
        std::set<std::string> named;
        for (const auto& id : anchors->phrases) {
            if (!named.insert(id).second) return invalid("phrase " + id + " is named twice");
            const auto& ps = parsed.value().phrases;
            auto it = std::find_if(ps.begin(), ps.end(), [&](const IdentityPhrase& p) { return p.id == id; });
            if (it == ps.end()) return invalid("phrase " + id + " is not in the anchors");
            if (it->role != "hook" && it->role != "answer" && it->role != "quote")
                return invalid("phrase " + id + " has role '" + it->role + "', not hook, answer or quote");
            if (it->role == "quote") anyLane = true;  // phrase lanes are chart lane codes: never mapped to track names
        }
        Json ids = Json::array();
        for (const auto& id : named) ids.push(Json(id));
        link = JsonObject{{"sha256", Json(sha256Hex(anchors->text))}, {"phrases", ids}};
    }
    std::set<std::string> seen;
    for (const auto& h : hooks) {
        if (!seen.insert(h).second) return invalid("hook " + h + " is named twice");
        auto it = laneOf.find(h);
        if (it == laneOf.end()) return invalid("hook " + h + " is not a logical id of the sidecar");
        if (!anyLane && it->second != lead)
            return invalid("hook " + h + " is in lane '" + it->second + "', outside the lead lane");
    }
    Json list = Json::array();
    for (const auto& h : seen) list.push(JsonObject{{"logical_id", Json(h)}, {"lane", Json(laneOf.at(h))}});
    Json out = Json::object();
    out["schema"] = kOccurrenceLockSchema;
    out["id_scheme"] = kOccurrenceIdScheme;
    out["sidecar_sha256"] = sha256Hex(sidecarText);
    out["lead"] = lead;
    out["hooks"] = list;
    out["anchors"] = link;
    return out;
}

Result<Json> checkLock(const Json& lock, const std::string& lockText, const std::vector<Json>& joins) {
    if (!lock.isObject() || lock["schema"].asString() != kOccurrenceLockSchema || !isHex64(lock["sidecar_sha256"]) ||
        !lock["hooks"].isArray() || lock["hooks"].asArray().empty())
        return invalid("not an mg.chart.occurrence-lock/1 lock");
    std::set<std::string> locked;
    for (const auto& h : lock["hooks"].asArray()) {
        if (!h["logical_id"].isString()) return invalid("a lock hook has no logical_id");
        locked.insert(h["logical_id"].asString());
    }
    if (joins.empty()) return invalid("a lock check needs at least one join");
    std::string code;
    std::string expected = lock["sidecar_sha256"].asString();
    Json changed = Json::array();
    for (std::size_t k = 0; k < joins.size(); ++k) {
        const auto& j = joins[k];
        if (!j.isObject() || j["schema"].asString() != kOccurrencesJoinSchema || !isHex64(j["before_sha256"]) ||
            !isHex64(j["after_sha256"]) || !j["occurrences"].isArray())
            return invalid("join " + std::to_string(k + 1) + " is not an mg.occurrences.join/1 join");
        if (j["before_sha256"].asString() != expected) {
            code = "chart.lock.stale";
            break;
        }
        expected = j["after_sha256"].asString();
        for (const auto& o : j["occurrences"].asArray())
            if (o["logical_before"].isString() && locked.count(o["logical_before"].asString()))
                changed.push(JsonObject{{"logical_id", o["logical_before"]}, {"kind", o["kind"]},
                                        {"occurrence_id", o["occurrence_id"]}, {"lane", o["lane"]}, {"section", o["section"]}});
    }
    if (code.empty() && !changed.asArray().empty()) code = "chart.lock.occurrence_changed";
    Json out = Json::object();
    out["schema"] = kLockCheckSchema;
    out["lock_sha256"] = sha256Hex(lockText);
    out["status"] = code.empty() ? "pass" : "refused";
    out["code"] = code.empty() ? Json() : Json(code);
    out["joins"] = static_cast<std::int64_t>(joins.size());
    out["changed"] = code == "chart.lock.stale" ? Json::array() : changed;
    return out;
}
}  // namespace mg::chart
