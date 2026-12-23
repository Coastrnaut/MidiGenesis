// MG-2983: provider run record (see provider_run_record.h). Reads values only: no dispatcher, no provider object, no key.
#include "midigenesis/orchestration/provider_run_record.h"

#include <algorithm>
#include <set>

namespace mg::orch {

namespace {

std::string clip(const std::string& s, std::size_t max) {
    if (s.size() <= max) return s;
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}

void addUnique(Json& arr, std::vector<std::string>& seen, const std::string& v) {
    if (std::find(seen.begin(), seen.end(), v) != seen.end()) return;
    seen.push_back(v);
    arr.push(Json(v));
}

}  // namespace

Json providerRunRecord(const RoutingTable& table, const ai::ProviderProfileRegistry& registry, const std::vector<std::string>& sessionRoles,
                       const std::map<std::string, std::string>& taskByRole, const std::vector<RoleOutcome>& outcomes,
                       const std::vector<AnswerAttempt>& attempts) {
    std::set<std::string> requested(sessionRoles.begin(), sessionRoles.end());
    if (requested.empty())
        for (const auto& r : defaultSessionRoles()) requested.insert(r);
    requested.insert(kReviewerRole);
    const std::vector<std::string> order = coordinatorRoles();
    std::vector<std::string> runOrder;
    for (const auto& r : order)
        if (requested.count(r)) runOrder.push_back(r);
    const std::set<std::string> known(order.begin(), order.end());

    Json rows = Json::array(), announcements = Json::array(), problems = Json::array(), unknown = Json::array();
    std::vector<std::string> unknownSeen;
    std::int64_t fallbackCount = 0;
    for (const auto& o : outcomes)
        if (!known.count(o.role)) addUnique(unknown, unknownSeen, o.role);
    for (const auto& a : attempts)
        if (!known.count(a.role)) addUnique(unknown, unknownSeen, a.role);

    for (const auto& role : runOrder) {
        Json row = Json::object();
        row["role"] = role;
        row["stage"] = sessionStageName(*coordinatorStage(role));
        const auto task = taskByRole.find(role);
        auto sel = table.select(role, task == taskByRole.end() ? std::string_view() : std::string_view(task->second));
        std::string route = "offline", source = "default", kind, origin, model, label;
        if (sel) {
            source = routeSourceName(sel.value().source);
            if (!sel.value().target.offline) {
                route = sel.value().target.profileId;
                if (const ai::ProviderProfile* p = registry.find(route)) {
                    kind = ai::providerKindName(p->kind);
                    origin = p->origin;
                    model = p->model;
                    label = p->label;
                } else {
                    kind = origin = model = label = "missing";
                    problems.push(Json("profile missing: " + role + ": " + route));
                }
            }
        } else {
            problems.push(Json("route not selected: " + role + ": " + sel.error().code));
        }
        row["route"] = route;
        row["source"] = source;
        row["kind"] = kind;
        row["origin"] = origin;
        row["model"] = model;
        row["label"] = label;
        bool fallback = false;
        std::string code;
        for (const auto& o : outcomes) {
            if (o.role != role || !o.fallback) continue;
            const std::string c = o.fallbackReasonCode.empty() ? std::string("fallback") : o.fallbackReasonCode;
            if (!fallback) code = c;
            fallback = true;
            ++fallbackCount;
            announcements.push(Json("offline fallback (announced): role " + role + ": " + c));
        }
        row["fallback"] = fallback;
        row["fallback_code"] = code;
        rows.push(row);
    }

    // Repair turns and outcome counts, per role in run order (then any other role in first-seen order).
    std::vector<std::string> attemptRoles;
    for (const auto& r : order)
        for (const auto& a : attempts)
            if (a.role == r) { attemptRoles.push_back(r); break; }
    for (const auto& r : unknownSeen)
        for (const auto& a : attempts)
            if (a.role == r) { attemptRoles.push_back(r); break; }
    Json turns = Json::array();
    std::int64_t first = 0, repaired = 0, rejectedAgain = 0, notRepaired = 0;
    for (const auto& role : attemptRoles) {
        std::vector<AnswerAttempt> mine;
        for (const auto& a : attempts)
            if (a.role == role) mine.push_back(a);
        std::stable_sort(mine.begin(), mine.end(), [](const AnswerAttempt& x, const AnswerAttempt& y) { return x.attempt < y.attempt; });
        bool complete = true;
        for (const auto& a : mine) {
            if (a.accepted) continue;
            for (const auto& [field, value] : {std::pair<const char*, const std::string*>{"reason", &a.reason}, {"path", &a.path}, {"message", &a.message}})
                if (value->empty()) {
                    complete = false;
                    problems.push(Json("repair turn incomplete: " + role + " attempt " + std::to_string(a.attempt) + ": " + field));
                }
        }
        for (std::size_t i = 1; i < mine.size(); ++i) {
            const AnswerAttempt& prev = mine[i - 1];
            Json t = Json::object();
            t["role"] = role;
            t["attempt"] = mine[i].attempt;
            t["reason"] = prev.reason;
            t["path"] = prev.path;
            t["message"] = clip(prev.message, kRepairMessageMaxBytes);
            t["outcome"] = mine[i].accepted ? "accepted" : "rejected";
            turns.push(t);
        }
        if (!complete || mine.empty()) continue;
        const bool last = mine.back().accepted;
        if (mine.size() == 1) (last ? first : notRepaired) += 1;
        else (last ? repaired : rejectedAgain) += 1;
    }
    Json counts = Json::object();
    counts["first_answer_accepted"] = first;
    counts["repaired_accepted"] = repaired;
    counts["repair_rejected"] = rejectedAgain;
    counts["not_repaired"] = notRepaired;

    Json j = Json::object();
    j["roles"] = rows;
    j["announcements"] = announcements;
    j["fallback_count"] = fallbackCount;
    j["repair_turns"] = turns;
    j["counts"] = counts;
    j["unknown_roles"] = unknown;
    j["problems"] = problems;
    return j;
}

}  // namespace mg::orch
