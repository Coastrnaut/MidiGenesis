// MG-2870: launch prerequisites, the refused plan and the retained flow work of `studio song create` (studio_song_launch.h).
#include "studio_song_launch.h"

#include <algorithm>
#include <vector>

#include "midigenesis/core/project.h"

namespace mg::studio {

namespace {
Json item(const char* name, const char* status, const std::string& detail) {
    Json j = Json::object();
    j["name"] = name;
    j["status"] = status;
    j["detail"] = detail;
    return j;
}
}  // namespace

Json launchPrerequisites(const std::string& providerName, const std::string& refusedAt, const std::string& reasonCode, bool briefSaved) {
    Json a = Json::array();
    a.push(item("brief", "ok", briefSaved ? "the brief was read and saved before any request" : "the brief was read; nothing was saved"));
    a.push(item("provider", "ok", "resolved: " + providerName));
    if (refusedAt == "consent") {
        // MG-1379: any other code than the missing consent is the store's own: whether consent was given is not known.
        const bool unread = !reasonCode.empty() && reasonCode != "studio.consent.required";
        Json refused = item("consent", "refused", unread ? "the consent record cannot be read" : "no consent is recorded for this provider class");
        if (!reasonCode.empty()) refused["reason_code"] = reasonCode;  // MG-1379
        a.push(refused);
        a.push(item("budget", "not_checked", "checked only after consent"));
    } else if (refusedAt == "budget") {
        a.push(item("consent", "ok", "consent is recorded for this provider class"));
        Json refused = item("budget", "refused", "the budget session does not admit the request");
        if (!reasonCode.empty()) refused["reason_code"] = reasonCode;  // MG-1379
        a.push(refused);
    } else {
        a.push(item("consent", "ok", "consent is recorded for this provider class"));
        a.push(item("budget", "ok", "the budget session admits the request"));
    }
    return a;
}

Json refusedPlanJson(const orch::LlmPlanOutcome& outcome, int repairTurnsUsed) {
    Json j = Json::object();
    j["attempt"] = outcome.attempt;
    j["text_sha256"] = sha256Hex(outcome.refusedMgl);
    std::int64_t lines = outcome.refusedMgl.empty() ? 0 : static_cast<std::int64_t>(std::count(outcome.refusedMgl.begin(), outcome.refusedMgl.end(), '\n'));
    if (!outcome.refusedMgl.empty() && outcome.refusedMgl.back() != '\n') ++lines;
    j["lines"] = lines;
    const orch::PlanReason* at = nullptr;
    for (const auto& r : outcome.reasons)
        if (!r.where.empty()) {
            at = &r;
            break;
        }
    if (!at && !outcome.reasons.empty()) at = &outcome.reasons.front();
    Json located = Json::object();
    located["code"] = at ? at->code : std::string();
    located["where"] = at ? at->where : std::string();
    located["message"] = at ? at->message : std::string();
    j["located"] = located;
    j["reasons"] = static_cast<std::int64_t>(outcome.reasons.size());
    j["repair_turns_used"] = repairTurnsUsed;
    j["repair_limit"] = orch::kMaxLlmPlanRepairTurns;
    return j;
}

Json retainedJson(const std::string& draft, const std::string& reached, const std::string& headRevision) {
    static const std::vector<std::string> kSteps = {"brief", "plan", "review", "generate", "approve"};
    Json steps = Json::array();
    for (const auto& s : kSteps) {
        steps.push(Json(s));
        if (s == reached) break;
    }
    if (reached.empty()) steps = Json::array();
    Json j = Json::object();
    j["draft"] = draft;
    j["steps"] = steps;
    j["revision"] = headRevision;
    return j;
}

}  // namespace mg::studio
