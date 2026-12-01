// Session integration gate helpers (MG-376). Contract: specs/376-mg-376-session-integration-gate/contracts/session-gate.md.
#include "midigenesis/orchestration/session_gate.h"

#include <algorithm>
#include <vector>

#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_service.h"

namespace mg::orch {

Result<Json> sessionFingerprint(ws::WorkspaceService& song, const ws::SessionId& session) {
    std::string mainHash, targetHash;
    {
        auto main = song.snapshot("main");
        if (!main.ok()) return main.error();
        mainHash = main.value().revision.envelopeHash;
    }
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto view = loadSessionFrom(*rd.value(), session);
    if (!view.ok()) return view.error();
    auto decisions = sessionDecisions(*rd.value(), session);
    if (!decisions.ok()) return decisions.error();
    rd.value().reset();
    {
        auto target = song.snapshot(view.value().record.branch.str());
        if (!target.ok()) return target.error();
        targetHash = target.value().revision.envelopeHash;
    }
    const SessionView& v = view.value();
    Json j = Json::object();
    j["schema"] = kSessionFingerprintSchema;
    Json s = Json::object();
    s["id"] = v.record.id.str();
    s["mode"] = std::string(ws::sessionModeName(v.record.mode));
    s["status"] = std::string(ws::sessionStatusName(v.record.status));
    s["stage"] = std::string(durableSessionStageName(v.stage));
    s["branch"] = v.record.branch.str();
    j["session"] = s;
    std::vector<const SessionTaskView*> tasks;
    for (const auto& t : v.tasks) tasks.push_back(&t);
    std::sort(tasks.begin(), tasks.end(), [](const auto* a, const auto* b) { return a->key < b->key; });
    Json arr = Json::array();
    for (const auto* t : tasks) {
        Json o = Json::object();
        o["key"] = t->key;
        o["id"] = t->record.id.str();
        o["state"] = std::string(taskStateName(t->state));
        o["transitions"] = static_cast<std::int64_t>(t->transitionCount());
        o["assignment_version"] = static_cast<std::int64_t>(t->assignmentVersion);
        o["provider_profile"] = t->assignment.providerProfile;
        arr.push(o);
    }
    j["tasks"] = arr;
    j["decisions"] = static_cast<std::int64_t>(decisions.value().size());
    j["main_hash"] = mainHash;
    j["target_hash"] = targetHash;
    return j;
}

Result<RequestCensus> requestCensus(ws::WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto attempts = rd.value()->attempts(std::nullopt, 1000000);
    if (!attempts.ok()) return attempts.error();
    RequestCensus c;
    for (const auto& a : attempts.value()) {
        ++c.attempts;
        ++c.byState[std::string(ws::dispatchStateName(a.state))];
        if (a.state == ws::DispatchState::Dispatched) ++c.dispatched;
    }
    auto open = rd.value()->openProviderAttempts();
    if (!open.ok()) return open.error();
    c.openLedgerAttempts = open.value().size();
    return c;
}

}  // namespace mg::orch
