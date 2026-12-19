// MG-3687: the occurrence lock. See include/midigenesis/mgl/occurrence_lock.h.
#include "midigenesis/mgl/occurrence_lock.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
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

// ---------------- MG-3748: lane codes and hook selectors ----------------
namespace mg::chart {
namespace {
std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
// Pattern name and song-order pass key of an occurrence key "<pattern>#<n>@<placement>/r<repeat>...".
struct Pass {
    std::string pattern;
    std::vector<long long> order;  // the numbers of the placement, then the repeat
    std::string text;              // placement and repeat, for ties
    bool operator<(const Pass& o) const { return order != o.order ? order < o.order : text < o.text; }
    bool operator==(const Pass& o) const { return order == o.order && text == o.text; }
};
std::optional<Pass> passOf(const Json& occurrence) {
    if (!occurrence.isString()) return std::nullopt;
    const std::string key = occurrence.asString();
    const auto hash = key.find('#'), at = key.find('@');
    if (hash == std::string::npos || at == std::string::npos || hash == 0 || at < hash) return std::nullopt;
    Pass p;
    p.pattern = key.substr(0, hash);
    const auto slash = key.find('/', at);
    const std::string placement = key.substr(at + 1, slash == std::string::npos ? std::string::npos : slash - at - 1);
    std::string repeat;
    if (slash != std::string::npos && key.compare(slash, 2, "/r") == 0)
        for (std::size_t i = slash + 2; i < key.size() && std::isdigit(static_cast<unsigned char>(key[i])); ++i) repeat += key[i];
    for (std::size_t i = 0; i < placement.size();) {
        if (!std::isdigit(static_cast<unsigned char>(placement[i]))) { ++i; continue; }
        std::size_t j = i;
        while (j < placement.size() && std::isdigit(static_cast<unsigned char>(placement[j]))) ++j;
        p.order.push_back(std::stoll(placement.substr(i, std::min<std::size_t>(j - i, 15))));
        i = j;
    }
    p.order.push_back(repeat.empty() ? 0 : std::stoll(repeat.substr(0, 15)));
    p.text = placement + "/r" + repeat;
    return p;
}
// Per (lane, pattern): the sorted distinct passes.
std::map<std::pair<std::string, std::string>, std::vector<Pass>> passIndex(const Json& sidecar) {
    std::map<std::pair<std::string, std::string>, std::vector<Pass>> idx;
    for (const auto& r : sidecar["rows"].asArray())
        if (auto p = passOf(r["occurrence"])) idx[{r["lane"].asString(), p->pattern}].push_back(*p);
    for (auto& [k, v] : idx) {
        std::stable_sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
    }
    return idx;
}
std::optional<long long> number(const std::string& s) {
    if (s.empty() || s.size() > 9 || !std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; })) return std::nullopt;
    return std::stoll(s);
}
Result<std::vector<std::string>> selectorError(const std::string& m) {
    return Result<std::vector<std::string>>::fail("chart.lock.selector", m);
}
}  // namespace

Result<std::string> resolveSidecarLane(const Json& sidecar, const std::string& lane) {
    if (!sidecar.isObject() || sidecar["schema"].asString() != kOccurrencesSchema || !sidecar["rows"].isArray())
        return Result<std::string>::fail("chart.lock.invalid", "not an mg.export.occurrences/1 sidecar");
    std::vector<std::string> tracks;  // in first-seen order
    for (const auto& r : sidecar["rows"].asArray())
        if (r["lane"].isString() && std::find(tracks.begin(), tracks.end(), r["lane"].asString()) == tracks.end())
            tracks.push_back(r["lane"].asString());
    const auto dialect = dialectFromName(sidecar["dialect"].asString());
    auto codeOf = [&](const std::string& track) -> std::string {
        if (!dialect) return {};
        for (const auto& l : dialectInfo(*dialect).lanes)
            if (l.trackName == track) return l.code;
        return {};
    };
    if (std::find(tracks.begin(), tracks.end(), lane) != tracks.end()) return lane;
    for (const auto& t : tracks)
        if (!lane.empty() && codeOf(t) == lane) return t;
    std::vector<std::string> loose;
    for (const auto& t : tracks)
        if (!lane.empty() && (lower(t) == lower(lane) || lower(codeOf(t)) == lower(lane))) loose.push_back(t);
    if (loose.size() == 1) return loose.front();
    std::string codes;
    for (const auto& t : tracks) codes += (codes.empty() ? "" : ", ") + (codeOf(t).empty() ? "'" + t + "'" : codeOf(t));
    return Result<std::string>::fail("chart.lock.lane", "lane '" + lane + "' is not in the sidecar; its lanes are " + codes);
}

std::vector<std::string> rowSelectors(const Json& sidecar) {
    const auto idx = passIndex(sidecar);
    std::vector<std::string> out;
    for (const auto& r : sidecar["rows"].asArray()) {
        const auto p = passOf(r["occurrence"]);
        if (!p) { out.emplace_back(); continue; }
        const auto& v = idx.at({r["lane"].asString(), p->pattern});
        const auto k = std::lower_bound(v.begin(), v.end(), *p) - v.begin() + 1;
        out.push_back(p->pattern + "[" + std::to_string(k) + "]");
    }
    return out;
}

Result<std::vector<std::string>> selectHooks(const Json& sidecar, const std::string& leadTrack,
                                             const std::vector<std::string>& items, const std::map<std::string, int>* barOf) {
    const auto idx = passIndex(sidecar);
    std::set<std::string> ids;  // logical ids of the sidecar
    for (const auto& r : sidecar["rows"].asArray())
        if (r["logical_id"].isString()) ids.insert(r["logical_id"].asString());
    std::set<std::string> chosen;
    for (const auto& item : items) {
        if (item.empty()) return selectorError("an empty --hook item");
        if (ids.count(item)) {  // a logical id: kept as given (makeLock checks its lane)
            if (!chosen.insert(item).second) return selectorError("hook " + item + " is named twice");
            continue;
        }
        std::set<std::string> picked;
        if (const auto dots = item.find(".."); dots != std::string::npos) {
            const auto a = number(item.substr(0, dots)), b = number(item.substr(dots + 2));
            if (!a || !b || *a < 1 || *b < *a) return selectorError("bar range '" + item + "' is not A..B with 1 <= A <= B");
            if (!barOf) return selectorError("bar range '" + item + "' needs --midi with the export the sidecar describes");
            for (const auto& r : sidecar["rows"].asArray()) {
                if (r["lane"].asString() != leadTrack || !r["logical_id"].isString()) continue;
                const auto bar = barOf->find(r["midi_id"].asString());
                if (bar != barOf->end() && bar->second >= *a && bar->second <= *b) picked.insert(r["logical_id"].asString());
            }
        } else {
            std::string name = item;
            std::optional<std::string> which;
            if (const auto open = item.find('['); open != std::string::npos) {
                if (item.back() != ']' || open == 0) return selectorError("selector '" + item + "' is not NAME, NAME[K] or NAME[last]");
                name = item.substr(0, open);
                which = item.substr(open + 1, item.size() - open - 2);
            }
            const auto it = idx.find({leadTrack, name});
            if (it == idx.end()) return selectorError("pattern '" + name + "' has no note in the lead lane '" + leadTrack + "'");
            const auto& passes = it->second;
            std::optional<Pass> only;
            if (which) {
                const auto k = *which == "last" ? std::optional<long long>(static_cast<long long>(passes.size())) : number(*which);
                if (!k || *k < 1 || *k > static_cast<long long>(passes.size()))
                    return selectorError("selector '" + item + "': pattern '" + name + "' has " + std::to_string(passes.size()) +
                                         " pass(es) in the lead lane; use 1.." + std::to_string(passes.size()) + " or last");
                only = passes[static_cast<std::size_t>(*k - 1)];
            }
            for (const auto& r : sidecar["rows"].asArray()) {
                if (r["lane"].asString() != leadTrack || !r["logical_id"].isString()) continue;
                const auto p = passOf(r["occurrence"]);
                if (p && p->pattern == name && (!only || *p == *only)) picked.insert(r["logical_id"].asString());
            }
        }
        if (picked.empty()) return selectorError("'" + item + "' selects no note of the lead lane '" + leadTrack + "'");
        for (const auto& id : picked)
            if (!chosen.insert(id).second) return selectorError("hook " + id + " is selected twice (by '" + item + "')");
    }
    return std::vector<std::string>(chosen.begin(), chosen.end());
}
}  // namespace mg::chart
