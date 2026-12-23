// MG-3018: role change report (changed bars, tracks, author and accept state per role change). See role_change_report.h.
#include "midigenesis/orchestration/role_change_report.h"

#include <algorithm>
#include <map>
#include <set>
#include <type_traits>
#include <utility>

namespace mg::orch {

namespace {

bool knownState(const std::string& s) {
    return s == "pending" || s == "accepted" || s == "partial" || s == "declined";
}

struct NoteRef {
    const Track* track = nullptr;
    const Note* note = nullptr;
};

std::map<StableId, NoteRef> noteIndex(const Composition& base) {
    std::map<StableId, NoteRef> idx;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes) idx[n.id] = NoteRef{&t, &n};
    return idx;
}

int barOf(const Composition& base, Tick tick) { return base.timeMap.tickToBar(std::max<Tick>(0, tick)).bar + 1; }

Json intArray(const std::set<int>& v) {
    Json a = Json::array();
    for (int x : v) a.push(Json(x));
    return a;
}
Json textArray(const std::set<std::string>& v) {
    Json a = Json::array();
    for (const auto& x : v) a.push(Json(x));
    return a;
}

template <class S>
std::string joinOrNone(const S& items) {
    std::string out;
    for (const auto& x : items) {
        if (!out.empty()) out += ", ";
        if constexpr (std::is_same_v<typename S::value_type, int>) out += std::to_string(x);
        else out += x;
    }
    return out.empty() ? "none" : out;
}

void collect(const Composition& base, const std::map<StableId, NoteRef>& idx, const NotePatch& patch, std::set<int>& bars,
             std::set<std::string>* tracks) {
    for (const auto& a : patch.add) {
        bars.insert(barOf(base, a.start));
        if (tracks) tracks->insert(a.track);
    }
    for (StableId id : patch.remove) {
        auto it = idx.find(id);
        if (it == idx.end()) continue;
        bars.insert(barOf(base, it->second.note->start));
        if (tracks) tracks->insert(it->second.track->name);
    }
    for (const auto& m : patch.modify) {
        auto it = idx.find(m.id);
        if (it == idx.end()) continue;
        bars.insert(barOf(base, it->second.note->start));
        if (m.start) bars.insert(barOf(base, *m.start));
        if (tracks) tracks->insert(it->second.track->name);
    }
}

}  // namespace

Result<std::vector<RoleChange>> roleChangesFromJson(const Json& changes) {
    using R = Result<std::vector<RoleChange>>;
    if (!changes.isArray()) return R::fail("orch.change_report.malformed", "the changes are not a list");
    std::vector<RoleChange> out;
    for (const Json& c : changes.asArray()) {
        if (!c.isObject()) return R::fail("orch.change_report.malformed", "a change is not an object");
        RoleChange rc;
        if (!c["role"].isString() || c["role"].asString().empty())
            return R::fail("orch.change_report.role", "a change has no role name");
        rc.role = c["role"].asString();
        if (c.contains("author")) {
            if (!c["author"].isString()) return R::fail("orch.change_report.malformed", "the author of a " + rc.role + " change is not text");
            rc.author = c["author"].asString();
        }
        if (c.contains("accept_state")) {
            if (!c["accept_state"].isString() || !knownState(c["accept_state"].asString()))
                return R::fail("orch.change_report.accept_state", "a " + rc.role + " change has an unknown accept state");
            rc.acceptState = c["accept_state"].asString();
        }
        auto patch = notePatchFromJson(c["patch"]);
        if (!patch) return R::fail("orch.change_report.patch", "the patch of a " + rc.role + " change: " + patch.error().message);
        rc.patch = std::move(patch).take();
        out.push_back(std::move(rc));
    }
    return out;
}

std::vector<int> changedBars(const Composition& base, const NotePatch& patch) {
    std::set<int> bars;
    collect(base, noteIndex(base), patch, bars, nullptr);
    return {bars.begin(), bars.end()};
}

Result<Json> roleChangeReport(const Composition& base, const std::vector<RoleChange>& changes) {
    const auto idx = noteIndex(base);
    std::vector<std::string> order;
    std::map<std::string, Json> roleChanges;
    std::map<std::string, std::set<int>> roleBars;
    Json lines = Json::array();
    std::map<std::string, int> counter;
    for (const auto& c : changes) {
        if (c.role.empty()) return Result<Json>::fail("orch.change_report.role", "a change has no role name");
        if (c.acceptState && !knownState(*c.acceptState))
            return Result<Json>::fail("orch.change_report.accept_state", "a " + c.role + " change has an unknown accept state");
        std::vector<StableId> ids = c.patch.remove;
        for (const auto& m : c.patch.modify) ids.push_back(m.id);
        for (StableId id : ids)
            if (!idx.count(id))
                return Result<Json>::fail("orch.change_report.unknown_note",
                                          "role " + c.role + " changes note " + std::to_string(id) + ", which is not in the base song");
        std::set<int> bars;
        std::set<std::string> tracks;
        collect(base, idx, c.patch, bars, &tracks);
        if (!roleChanges.count(c.role)) {
            order.push_back(c.role);
            roleChanges[c.role] = Json::array();
        }
        const int n = ++counter[c.role];
        const std::string author = c.author && !c.author->empty() ? *c.author : kNotRecorded;
        const std::string state = c.acceptState ? *c.acceptState : kNotRecorded;
        Json e = Json::object();
        e["index"] = Json(n);
        e["changed_bars"] = intArray(bars);
        e["changed_tracks"] = textArray(tracks);
        e["author"] = Json(author);
        e["accept_state"] = Json(state);
        roleChanges[c.role].push(std::move(e));
        roleBars[c.role].insert(bars.begin(), bars.end());
        lines.push(Json(c.role + " change " + std::to_string(n) + ": bars " + joinOrNone(bars) + ", tracks " + joinOrNone(tracks) +
                        ", author " + author + ", " + state));
    }
    Json roles = Json::array();
    for (const auto& r : order) {
        Json j = Json::object();
        j["role"] = Json(r);
        j["changed_bars"] = intArray(roleBars[r]);
        j["changes"] = roleChanges[r];
        roles.push(std::move(j));
    }
    Json report = Json::object();
    report["schema"] = Json(kRoleChangeReportSchema);
    report["roles"] = std::move(roles);
    report["lines"] = std::move(lines);
    return report;
}

}  // namespace mg::orch
