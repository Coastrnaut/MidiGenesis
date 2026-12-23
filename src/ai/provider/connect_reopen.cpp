// MG-2576: see include/midigenesis/ai/connect_reopen.h.
#include "midigenesis/ai/connect_reopen.h"

#include "midigenesis/ai/live_call_guard.h"

namespace mg::ai {

std::string reopenStateName(ReopenState s) {
    switch (s) {
    case ReopenState::OldRoute: return "old_route";
    case ReopenState::Current: return "current";
    case ReopenState::RetiredOffer: return "retired_offer";
    case ReopenState::RetiredNoOffer: return "retired_no_offer";
    }
    return "old_route";
}

namespace {
const ListedClaudeModel* findKept(const SavedConnection& saved) {
    if (!saved.hasKeptList || saved.model.empty()) return nullptr;
    for (const auto& m : saved.keptModels)
        if (m.id == saved.model) return &m;
    return nullptr;
}
}  // namespace

ReopenCheck checkSavedModelOnReopen(const SavedConnection& saved) {
    ReopenCheck c;  // requestsSent stays 0: nothing here can send
    const ListedClaudeModel* kept = findKept(saved);
    if (!kept) return c;  // old route
    if (kept->lifecycle != "retired") {
        c.state = ReopenState::Current;
        return c;
    }
    const ModelSelection offer = selectNewestOpus(saved.keptModels);
    const std::string head = "The saved Claude model " + saved.model + " is retired. Nothing was sent. ";
    if (offer.found) {
        c.state = ReopenState::RetiredOffer;
        c.offeredModel = offer.model.id;
        c.announcement = head + "Use " + offer.model.id + " instead?";
    } else {
        c.state = ReopenState::RetiredNoOffer;
        c.announcement = head + "Connect again to choose a model.";
    }
    return c;
}

SavedConnection applyReopenAnswer(SavedConnection saved, const ReopenCheck& check, bool accept) {
    if (accept && check.state == ReopenState::RetiredOffer && !check.offeredModel.empty()) saved.model = check.offeredModel;
    return saved;
}

NextStepModel nextStepModel(const SavedConnection& saved) {
    NextStepModel n;
    n.model = saved.model;
    const ListedClaudeModel* kept = findKept(saved);
    if (kept && kept->lifecycle == "retired") {
        n.reason = kSavedModelRetired;
        return n;
    }
    n.allowed = true;
    return n;
}

std::string connectEntryName(ConnectEntry e) {
    return e == ConnectEntry::SettingsAiSection ? "settings_ai_section" : "file_connect_ai";
}

ConnectFlow connectFlowSteps(ConnectEntry entry, const std::optional<DetectedLocal>& detected) {
    ConnectFlow f;
    f.entry = entry;
    f.steps.push_back("consent_statement");
    if (detected && isLoopbackHost(detected->host)) {
        f.localOffer = *detected;
        f.steps.push_back("local_offer");
    }
    f.steps.push_back("connect");
    return f;
}

Json reopenCheckToJson(const ReopenCheck& c) {
    Json j = Json::object();
    j["state"] = reopenStateName(c.state);
    j["announcement"] = c.announcement;
    j["requests_sent"] = c.requestsSent;
    j["offered_model"] = c.offeredModel;
    return j;
}

Json connectFlowToJson(const ConnectFlow& f) {
    Json j = Json::object();
    j["entry"] = connectEntryName(f.entry);
    Json steps = Json::array();
    for (const auto& s : f.steps) steps.push(s);
    j["steps"] = steps;
    if (f.localOffer) {
        Json o = Json::object();
        o["host"] = f.localOffer->host;
        o["model"] = f.localOffer->model;
        j["local_offer"] = o;
    } else {
        j["local_offer"] = Json();
    }
    return j;
}

}  // namespace mg::ai
