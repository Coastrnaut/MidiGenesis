// MG-2576: see include/midigenesis/ai/connect_reopen.h.
#include "midigenesis/ai/connect_reopen.h"

#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/model_parameters.h"

#include <algorithm>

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
bool datePassed(const ListedClaudeModel& m, std::int64_t nowEpoch) { return m.retiresEpoch > 0 && m.retiresEpoch / 86400 < nowEpoch / 86400; }
bool isRetired(const ListedClaudeModel& m, std::int64_t nowEpoch) { return m.lifecycle == "retired" || datePassed(m, nowEpoch); }
std::string retiredHead(const ListedClaudeModel& m, const char* so) {
    const std::string saved = "The saved Claude model " + m.id;
    if (m.lifecycle == "retired") return saved + " is marked as retired" + so;  // gate 12 list, B6 (decision 476)
    return saved + " was due to retire on " + utcDateOf(m.retiresEpoch) + so;
}
}  // namespace

ReopenCheck checkSavedModelOnReopen(const SavedConnection& saved, std::int64_t nowEpoch) {
    ReopenCheck c;  // requestsSent stays 0: nothing here can send
    const ListedClaudeModel* kept = findKept(saved);
    if (!kept) return c;  // old route
    if (!isRetired(*kept, nowEpoch)) {
        c.state = ReopenState::Current;
        return c;
    }
    std::vector<ListedClaudeModel> usable = saved.keptModels;
    usable.erase(std::remove_if(usable.begin(), usable.end(), [&](const auto& m) { return isRetired(m, nowEpoch); }), usable.end());
    const ModelSelection offer = selectNewestOpus(usable);
    const std::string head = retiredHead(*kept, ", so it won't be used. ");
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

NextStepModel nextStepModel(const SavedConnection& saved, std::int64_t nowEpoch) {
    NextStepModel n;
    n.model = saved.model;
    const ListedClaudeModel* kept = findKept(saved);
    if (kept && isRetired(*kept, nowEpoch)) {
        n.reason = kSavedModelRetired;
        n.message = retiredHead(*kept, ", so it isn't used. Nothing was sent. ") + "Connect again to choose a model.";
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

Json keptModelsToJson(const std::vector<ListedClaudeModel>& models) {
    Json a = Json::array();
    for (const auto& m : models) {
        Json o = Json::object();
        o["id"] = m.id;
        o["display_name"] = m.displayName;
        o["created_epoch"] = m.createdEpoch;
        o["lifecycle"] = m.lifecycle;
        if (!m.retiresAt.empty()) o["retires_at"] = m.retiresAt;
        o["line"] = m.line;
        o["line_known"] = m.lineKnown;
        o["list_index"] = m.listIndex;
        a.push(o);
    }
    return a;
}

std::vector<ListedClaudeModel> keptModelsFromJson(const Json& j) {
    std::vector<ListedClaudeModel> out;
    if (!j.isArray()) return out;
    for (const auto& e : j.asArray()) {
        if (!e.isObject()) continue;
        ListedClaudeModel m;
        m.id = e["id"].asString();
        if (m.id.empty() || m.id.size() > kMaxListedModelIdLength) continue;
        m.displayName = e["display_name"].asString(m.id);
        m.createdEpoch = e["created_epoch"].asInt();
        m.lifecycle = e["lifecycle"].asString("active");
        if (m.lifecycle.empty()) m.lifecycle = "active";
        if (const std::string at = e["retires_at"].asString(); at.size() <= 64) {
            m.retiresAt = at;
            m.retiresEpoch = parseRfc3339(at);  // 0 when unreadable: not stated
        }
        m.line = e["line"].asString();
        m.lineKnown = e["line_known"].asBool();
        m.listIndex = static_cast<int>(e["list_index"].asInt());
        out.push_back(std::move(m));
    }
    return out;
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
