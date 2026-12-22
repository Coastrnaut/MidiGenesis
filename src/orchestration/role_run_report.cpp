// MG-2826: the role run summary, the work record and the paired output-limit comparison (see role_run_report.h).
#include "midigenesis/orchestration/role_run_report.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/orchestration/specialist_stage.h"

namespace mg::orch {

std::string shortRoleName(std::string_view role) {
    constexpr std::string_view kEnd = "_specialist";
    if (role.size() > kEnd.size() && role.substr(role.size() - kEnd.size()) == kEnd) role.remove_suffix(kEnd.size());
    return std::string(role);
}

std::string roleOutcomeLine(const RoleOutcome& o) {
    const std::string name = shortRoleName(o.role);
    if (o.fallback) return name + ": " + (o.fallbackReasonCode.empty() ? std::string("fallback") : o.fallbackReasonCode) + ", fallback used";
    if (o.source == "model") return name + ": model-written";
    if (o.source == "mock") return name + ": mock";
    return name + ": offline";
}

Json roleRunSummary(const std::vector<RoleOutcome>& outcomes, bool allRolesModelWritten) {
    Json lines = Json::array();
    std::string text;
    for (const auto& o : outcomes) {
        const std::string line = roleOutcomeLine(o);
        lines.push(Json(line));
        text += line + "; ";
    }
    text += std::string("all_roles_model_written=") + (allRolesModelWritten ? "true" : "false");
    Json j = Json::object();
    j["lines"] = lines;
    j["all_roles_model_written"] = allRolesModelWritten;
    j["text"] = text;
    return j;
}

Json roleWorkRecord(const std::vector<std::string>& sessionRoles, const std::vector<RoleOutcome>& outcomes) {
    std::set<std::string> requested(sessionRoles.begin(), sessionRoles.end());
    if (requested.empty())
        for (const auto& r : defaultSessionRoles()) requested.insert(r);
    requested.insert(kReviewerRole);  // the review step always runs
    std::set<std::string> ran;
    for (const auto& o : outcomes) ran.insert(o.role);
    Json roles = Json::array(), skipped = Json::array(), notRun = Json::array();
    for (const auto& r : coordinatorRoles()) {
        const bool req = requested.count(r) > 0, did = ran.count(r) > 0;
        Json row = Json::object();
        row["role"] = r;
        row["stage"] = sessionStageName(*coordinatorStage(r));
        row["class"] = req ? "requested" : "optional";
        row["ran"] = did;
        roles.push(row);
        if (!req && !did) skipped.push(Json(r));
        if (req && !did) notRun.push(Json(r));
    }
    Json j = Json::object();
    j["roles"] = roles;
    j["optional_skipped"] = skipped;
    j["requested_not_run"] = notRun;
    return j;
}

namespace {

using NoteKey = std::tuple<int, Tick, Tick, int>;  // pitch, start, length, velocity

std::map<std::string, std::multiset<NoteKey>> notesByTrack(const Composition& c) {
    std::map<std::string, std::multiset<NoteKey>> m;
    for (const auto& t : c.tracks) {
        auto& s = m[t.name];
        for (const auto& n : t.notes) s.insert({n.pitch, n.start, n.duration, n.velocity});
    }
    return m;
}

// Notes in `a` and not in `b`, as a multiset difference.
std::int64_t onlyIn(const std::multiset<NoteKey>& a, const std::multiset<NoteKey>& b) {
    std::vector<NoteKey> d;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(d));
    return static_cast<std::int64_t>(d.size());
}

Json armJson(const std::map<std::string, std::multiset<NoteKey>>& before, const LimitArm& arm) {
    const auto after = notesByTrack(arm.after);
    std::set<std::string> names;
    for (const auto& [k, v] : before) names.insert(k);
    for (const auto& [k, v] : after) names.insert(k);
    static const std::multiset<NoteKey> kNone;
    std::int64_t added = 0, removed = 0;
    Json byTrack = Json::array();
    for (const auto& name : names) {
        const auto bi = before.find(name);
        const auto ai = after.find(name);
        const auto& b = bi == before.end() ? kNone : bi->second;
        const auto& a = ai == after.end() ? kNone : ai->second;
        const std::int64_t ad = onlyIn(a, b), re = onlyIn(b, a);
        added += ad;
        removed += re;
        Json row = Json::object();
        row["track"] = name;
        row["added"] = ad;
        row["removed"] = re;
        byTrack.push(row);
    }
    Json truncated = Json::array(), fallback = Json::array();
    for (const auto& o : arm.outcomes) {
        if (o.truncatedResponses > 0) truncated.push(Json(o.role));
        if (o.fallback) fallback.push(Json(o.role));
    }
    Json j = Json::object();
    j["output_limit"] = arm.outputLimit;
    j["request_hash"] = arm.requestHash;
    j["truncated_roles"] = truncated;
    j["fallback_roles"] = fallback;
    j["notes_added"] = added;
    j["notes_removed"] = removed;
    j["by_track"] = byTrack;
    return j;
}

}  // namespace

Result<Json> pairedLimitComparison(const Composition& before, const LimitArm& a, const LimitArm& b) {
    if (a.outputLimit < 1 || b.outputLimit < 1) return Result<Json>::fail("orch.compare.bad_limit", "each output limit must be at least 1");
    if (a.outputLimit == b.outputLimit) return Result<Json>::fail("orch.compare.same_limit", "the two arms must use different output limits");
    if (a.requestHash != b.requestHash)
        return Result<Json>::fail("orch.compare.request_differs", "the two arms must run the same edit request");
    const auto base = notesByTrack(before);
    const LimitArm& lo = a.outputLimit < b.outputLimit ? a : b;
    const LimitArm& hi = a.outputLimit < b.outputLimit ? b : a;
    Json arms = Json::array();
    arms.push(armJson(base, lo));
    arms.push(armJson(base, hi));
    Json j = Json::object();
    j["request_hash"] = a.requestHash;
    j["arms"] = arms;
    return j;
}

}  // namespace mg::orch
