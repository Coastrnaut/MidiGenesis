// MG-2922: the recovery view of an AI song run (see role_recovery.h).
#include "midigenesis/orchestration/role_recovery.h"

#include <algorithm>
#include <map>
#include <set>

namespace mg::orch {

Json roleRecoveryView(const std::vector<std::string>& sessionRoles, const std::vector<RoleOutcome>& outcomes) {
    std::set<std::string> requested(sessionRoles.begin(), sessionRoles.end());
    if (requested.empty())
        for (const auto& r : defaultSessionRoles()) requested.insert(r);
    requested.insert(kReviewerRole);  // the review step always runs (as in the MG-2826 work record)
    const std::vector<std::string> order = coordinatorRoles();
    const std::set<std::string> known(order.begin(), order.end());

    std::set<std::string> ran;
    std::map<std::string, std::string> fallbackCode;  // role -> code of its first fallback outcome
    Json unknown = Json::array();
    std::set<std::string> unknownSeen;
    for (const auto& o : outcomes) {
        if (!known.count(o.role)) {
            if (unknownSeen.insert(o.role).second) unknown.push(Json(o.role));
            continue;
        }
        ran.insert(o.role);
        if (o.fallback && !fallbackCode.count(o.role)) fallbackCode[o.role] = o.fallbackReasonCode.empty() ? "fallback" : o.fallbackReasonCode;
    }

    bool complete = true;
    Json skipped = Json::array(), never = Json::array(), recover = Json::array();
    Json damaged;  // null
    std::string damagedRole;
    for (const auto& r : order) {
        if (fallbackCode.count(r) && damagedRole.empty()) {
            damagedRole = r;
            damaged = Json::object();
            damaged["role"] = r;
            damaged["code"] = fallbackCode[r];
        }
    }
    if (!damagedRole.empty()) recover.push(Json(damagedRole));
    bool afterDamage = false;
    for (const auto& r : order) {
        const bool req = requested.count(r) > 0, did = ran.count(r) > 0;
        if (r == damagedRole) afterDamage = true;
        if (!req && !did) skipped.push(Json(r));
        if (req && !did) {
            complete = false;
            if (afterDamage) never.push(Json(r));
            if (r != damagedRole) recover.push(Json(r));
        }
    }
    Json j = Json::object();
    j["complete"] = complete;
    j["optional_skipped"] = skipped;
    j["damaged"] = damaged;
    j["damaged_count"] = static_cast<std::int64_t>(fallbackCode.size());
    j["never_attempted"] = never;
    j["recover"] = recover;
    j["unknown_roles"] = unknown;
    return j;
}

}  // namespace mg::orch
