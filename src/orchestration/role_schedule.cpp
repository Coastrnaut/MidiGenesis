// MG-1259 role-task schedule: declared scopes, overlap refusal before any call, merge order. See role_schedule.h.
#include "midigenesis/orchestration/role_schedule.h"

#include <algorithm>
#include <map>
#include <set>

namespace mg::orch {

namespace {

using S = Status;

std::vector<const RoleScheduleEntry*> inMergeOrder(const RoleSchedule& s) {
    std::vector<const RoleScheduleEntry*> out;
    for (const auto& e : s.entries) out.push_back(&e);
    std::stable_sort(out.begin(), out.end(),
                     [](const RoleScheduleEntry* a, const RoleScheduleEntry* b) { return a->mergePosition < b->mergePosition; });
    return out;
}

std::string joinTracks(const std::vector<std::string>& tracks) {
    if (tracks.empty()) return "all tracks";
    std::string out;
    for (const auto& t : tracks) out += (out.empty() ? "" : ", ") + t;
    return out;
}

// Shared tracks of two entries (empty vector + true = both are all-track entries), or false when disjoint.
bool sharedTracks(const RoleScheduleEntry& a, const RoleScheduleEntry& b, std::vector<std::string>& shared) {
    shared.clear();
    if (a.tracks.empty() && b.tracks.empty()) return true;
    if (a.tracks.empty()) { shared = b.tracks; return true; }
    if (b.tracks.empty()) { shared = a.tracks; return true; }
    for (const auto& t : a.tracks)
        if (std::find(b.tracks.begin(), b.tracks.end(), t) != b.tracks.end()) shared.push_back(t);
    return !shared.empty();
}

}  // namespace

Status validateRoleSchedule(const RoleSchedule& schedule) {
    std::set<std::string> keys;
    for (const auto& e : schedule.entries)
        if (!keys.insert(e.key).second) return S::fail("orch.schedule.duplicate", "role task " + e.key + " is scheduled twice");
    for (const auto& e : schedule.entries)
        if (e.firstBar < 1 || e.lastBar < e.firstBar)
            return S::fail("orch.schedule.scope", "role task " + e.key + " declares bars " + std::to_string(e.firstBar) + "-" +
                                                      std::to_string(e.lastBar) + "; bars are 1-based and first <= last");
    std::set<int> positions;
    for (const auto& e : schedule.entries) positions.insert(e.mergePosition);
    const int n = static_cast<int>(schedule.entries.size());
    if (static_cast<int>(positions.size()) != n || (n > 0 && (*positions.begin() != 1 || *positions.rbegin() != n)))
        return S::fail("orch.schedule.merge_order", "merge positions must be exactly 1.." + std::to_string(n) + ", each once");
    const auto order = inMergeOrder(schedule);
    std::vector<std::string> shared;
    for (std::size_t i = 0; i < order.size(); ++i)
        for (std::size_t j = i + 1; j < order.size(); ++j) {
            const auto& a = *order[i];
            const auto& b = *order[j];
            const int lo = std::max(a.firstBar, b.firstBar), hi = std::min(a.lastBar, b.lastBar);
            if (lo > hi || !sharedTracks(a, b, shared)) continue;
            return S::fail("orch.schedule.overlap", a.role + " (" + a.key + ") and " + b.role + " (" + b.key + ") both write " +
                                                        joinTracks(shared) + ", bars " + std::to_string(lo) + "-" + std::to_string(hi));
        }
    return okStatus();
}

Result<BatchReport> runScheduledBatch(ws::WorkspaceService& service, ws::IdGenerator& ids, const TaskGraph& plan,
                                      const ws::Snapshot& base, const RoleSchedule& schedule, std::vector<RoleJob> jobs,
                                      SharedBudget& budget, const ParallelOptions& options) {
    using R = Result<BatchReport>;
    if (auto v = validateRoleSchedule(schedule); !v.ok()) return v.error();
    std::map<std::string, const RoleScheduleEntry*> byKey;
    for (const auto& e : schedule.entries) byKey[e.key] = &e;
    std::set<std::string> jobKeys;
    for (const auto& j : jobs) {
        jobKeys.insert(j.key);
        if (!byKey.count(j.key)) return R::fail("orch.schedule.unscheduled", "role task " + j.key + " has no schedule entry");
    }
    for (const auto& e : schedule.entries)
        if (!jobKeys.count(e.key)) return R::fail("orch.schedule.unscheduled", "schedule entry " + e.key + " has no role task");
    std::stable_sort(jobs.begin(), jobs.end(), [&](const RoleJob& a, const RoleJob& b) {
        return byKey.at(a.key)->mergePosition < byKey.at(b.key)->mergePosition;
    });
    for (auto& j : jobs) {
        const auto& e = *byKey.at(j.key);
        j.scope = IngestScope::ownedBars(e.role, e.firstBar, e.lastBar, e.tracks);
    }
    return runParallelBatch(service, ids, plan, base, jobs, budget, options);
}

std::vector<std::string> roleScheduleCard(const RoleSchedule& schedule) {
    std::vector<std::string> out;
    for (const auto* e : inMergeOrder(schedule))
        out.push_back(std::to_string(e->mergePosition) + ". " + e->role + ": " + joinTracks(e->tracks) + ", bars " +
                      std::to_string(e->firstBar) + "-" + std::to_string(e->lastBar));
    return out;
}

Json roleScheduleCardJson(const RoleSchedule& schedule) {
    Json arr = Json::array();
    for (const auto* e : inMergeOrder(schedule)) {
        Json o = Json::object();
        o["position"] = Json(static_cast<std::int64_t>(e->mergePosition));
        o["key"] = e->key;
        o["role"] = e->role;
        Json tracks = Json::array();
        for (const auto& t : e->tracks) tracks.push(Json(t));
        o["tracks"] = tracks;
        o["first_bar"] = Json(static_cast<std::int64_t>(e->firstBar));
        o["last_bar"] = Json(static_cast<std::int64_t>(e->lastBar));
        arr.push(o);
    }
    return arr;
}

}  // namespace mg::orch
