// MG-2576 (extends MG-587) Qt-free check of the one-step connect residual decisions. Modes:
//   reopen (backlog.r8_303.ac01): a retired saved model is announced on reopen, nothing is sent, the offer updates the
//          setting and the next AI step uses the new model; a missing kept list takes the old route.
//   flow   (backlog.r8_303.ac02): File > Connect AI and the settings AI section give the same steps, consent first, and a
//          running LM Studio is offered only on a loopback host.
// Synthetic model lists and detection results only: no request is sent and no key exists in this program. Each mode rejects
// planted decisions reverted to the passed MG-587 behaviour.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/connect_reopen.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
constexpr std::int64_t kNow = 1798156800;  // 2026-12-25T00:00:00Z
ReopenCheck checkNow(const SavedConnection& s) { return checkSavedModelOnReopen(s, kNow); }
NextStepModel nextNow(const SavedConnection& s) { return nextStepModel(s, kNow); }
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

ListedClaudeModel model(const std::string& id, const std::string& line, const std::string& lifecycle, std::int64_t epoch, int index) {
    ListedClaudeModel m;
    m.id = id;
    m.displayName = id;
    m.line = line;
    m.lineKnown = true;
    m.lifecycle = lifecycle;
    m.createdEpoch = epoch;
    m.listIndex = index;
    return m;
}

std::vector<ListedClaudeModel> keptList() {
    return {model("claude-opus-new", "opus", "active", 300, 0), model("claude-sonnet-x", "sonnet", "active", 290, 1),
            model("claude-opus-mid", "opus", "deprecated", 250, 2), model("claude-opus-old", "opus", "retired", 100, 3)};
}

SavedConnection savedRetired() {
    SavedConnection s;
    s.model = "claude-opus-old";
    s.hasKeptList = true;
    s.keptModels = keptList();
    return s;
}

// The reverted (passed MG-587) behaviour: no reopen check; the saved model is used as it is.
ReopenCheck revertedCheck(const SavedConnection&) { return ReopenCheck{}; }
NextStepModel revertedNext(const SavedConnection& s) { return NextStepModel{true, s.model, ""}; }

// True when the decisions meet AC-1 on the retired case.
bool reopenHolds(const std::function<ReopenCheck(const SavedConnection&)>& checkFn,
                 const std::function<NextStepModel(const SavedConnection&)>& nextFn) {
    const SavedConnection s = savedRetired();
    const ReopenCheck c = checkFn(s);
    if (c.state != ReopenState::RetiredOffer || c.requestsSent != 0 || c.offeredModel != "claude-opus-new") return false;
    if (c.announcement.find("claude-opus-old") == std::string::npos || c.announcement.find("so it won't be used. ") == std::string::npos)  // the approved words; requestsSent is 0
        return false;
    if (nextFn(s).allowed) return false;  // declined or not yet answered: no AI step on the retired model
    const NextStepModel after = nextFn(applyReopenAnswer(s, c, true));
    return after.allowed && after.model == "claude-opus-new";
}

int reopenMode() {
    // AS1 + AS2: announced, 0 requests, offer accepted, the next step uses it.
    check(reopenHolds(checkNow, nextNow), "AC-1 retired saved model announced, offer applied");
    const SavedConnection s = savedRetired();
    const ReopenCheck c = checkNow(s);
    check(c.announcement == "The saved Claude model claude-opus-old is marked as retired, so it won't be used. Use claude-opus-new instead?",
          "announcement wording");
    // AS3: declining keeps the setting and holds the next step.
    const SavedConnection declined = applyReopenAnswer(s, c, false);
    check(declined.model == "claude-opus-old", "decline keeps the saved model");
    const NextStepModel held = nextNow(declined);
    check(!held.allowed && held.reason == kSavedModelRetired, "decline holds the next step with connect.saved_model_retired");
    check(held.message == "The saved Claude model claude-opus-old is marked as retired, so it isn't used. Nothing was sent. Connect again to choose a model.",
          "hold text is the existing no-offer announcement");
    // The kept list survives the settings round trip (providers/claude/keptModelList).
    const auto back = keptModelsFromJson(Json::parse(keptModelsToJson(s.keptModels).dump()).value());
    check(back.size() == s.keptModels.size() && back[3].id == "claude-opus-old" && back[3].lifecycle == "retired" &&
              selectNewestOpus(back).model.id == "claude-opus-new",
          "kept list JSON round trip");
    // Pin flag kept as it was.
    SavedConnection pinned = s;
    pinned.pinned = true;
    check(applyReopenAnswer(pinned, c, true).pinned && !applyReopenAnswer(s, c, true).pinned, "pin flag kept on accept");
    // AS4: old route without a kept list, or a list that does not name the saved model.
    SavedConnection legacy = s;
    legacy.hasKeptList = false;
    legacy.keptModels.clear();
    const ReopenCheck lc = checkNow(legacy);
    check(lc.state == ReopenState::OldRoute && lc.announcement.empty() && lc.requestsSent == 0, "old route without a kept list");
    check(nextNow(legacy).allowed && nextNow(legacy).model == "claude-opus-old", "old route next step unchanged");
    SavedConnection unnamed = s;
    unnamed.model = "claude-opus-unlisted";
    check(checkNow(unnamed).state == ReopenState::OldRoute, "old route when the kept list does not name it");
    // Current model: no announcement. Unknown lifecycle reads as active (MG-587's parser default).
    SavedConnection current = s;
    current.model = "claude-opus-new";
    check(checkNow(current).state == ReopenState::Current && checkNow(current).announcement.empty(),
          "current model not announced");
    // AS5: no non-retired Opus left.
    SavedConnection noOpus = s;
    noOpus.keptModels = {model("claude-opus-old", "opus", "retired", 100, 0), model("claude-sonnet-x", "sonnet", "active", 290, 1)};
    const ReopenCheck nc = checkNow(noOpus);
    check(nc.state == ReopenState::RetiredNoOffer && nc.offeredModel.empty() &&
              nc.announcement == "The saved Claude model claude-opus-old is marked as retired, so it won't be used. Connect again to choose a model.",
          "retired with no replacement offered");
    check(applyReopenAnswer(noOpus, nc, true).model == "claude-opus-old", "accept without an offer changes nothing");
    // A date in the kept list: retired from the day after it (UTC), also without the word; the date survives the settings.
    auto dated = [](ListedClaudeModel m, const std::string& at) {
        m.retiresAt = at;
        m.retiresEpoch = parseRfc3339(at);
        return m;
    };
    SavedConnection d;
    d.model = "claude-opus-a";
    d.hasKeptList = true;
    auto withDate = [&](const std::string& a, const std::string& b) {
        d.keptModels = keptModelsFromJson(Json::parse(keptModelsToJson({dated(model("claude-opus-a", "opus", "active", 300, 0), a),
                                                                        dated(model("claude-opus-b", "opus", "active", 200, 1), b),
                                                                        model("claude-opus-c", "opus", "active", 100, 2)}).dump()).value());
        return checkNow(d);
    };
    const ReopenCheck past = withDate("2026-12-20T00:00:00Z", "");
    check(past.state == ReopenState::RetiredOffer && past.requestsSent == 0 &&
              past.announcement == "The saved Claude model claude-opus-a was due to retire on 2026-12-20, so it won't be used. Use claude-opus-b instead?",
          "passed date announced: " + past.announcement);
    check(!nextNow(d).allowed && nextNow(d).message.find("was due to retire on 2026-12-20, so it isn't used. Nothing was sent. ") != std::string::npos, "passed date holds the next step");
    check(withDate("2026-12-20T00:00:00Z", "2026-12-24T23:59:59Z").offeredModel == "claude-opus-c", "a model whose own date has passed is not offered");
    for (const char* at : {"2026-12-25T00:00:00Z", "2027-06-01T00:00:00Z", "", "soon"})
        check(withDate(at, "").state == ReopenState::Current && nextNow(d).allowed, std::string("no warning for the date '") + at + "'");
    // No key or account text in the output.
    const std::string dumped = reopenCheckToJson(c).dump();
    check(dumped.find("sk-") == std::string::npos && dumped.find("Bearer") == std::string::npos, "no key text in the output");
    check(reopenCheckToJson(c)["requests_sent"].asInt() == 0, "requests_sent 0 in JSON");
    // Planted: MG-587 reverted (the retired saved model used silently).
    const bool caught = !reopenHolds(revertedCheck, revertedNext);
    std::printf("planted fault (saved retired model used silently, MG-587 reverted): %s\n", caught ? "caught" : "MISSED");
    check(caught, "planted reverted reopen rejected");
    std::printf("reopen: %s\n", reopenCheckToJson(c).dump().c_str());
    if (failures) return 1;
    std::printf("mg2576_connect_reopen_check reopen: OK\n");
    return 0;
}

using FlowFn = std::function<ConnectFlow(ConnectEntry, const std::optional<DetectedLocal>&)>;
bool flowHolds(const FlowFn& fn) {
    const std::optional<DetectedLocal> local = DetectedLocal{"127.0.0.1", "qwen-test-model"};
    const std::optional<DetectedLocal> remote = DetectedLocal{"lmstudio.example.invalid", "qwen-test-model"};
    for (const auto& d : {local, remote, std::optional<DetectedLocal>{}}) {
        const auto a = fn(ConnectEntry::FileConnectAi, d), b = fn(ConnectEntry::SettingsAiSection, d);
        if (a.steps != b.steps || a.steps.empty() || a.steps.front() != "consent_statement" || a.steps.back() != "connect") return false;
    }
    const std::vector<std::string> withLocal{"consent_statement", "local_offer", "connect"};
    const std::vector<std::string> without{"consent_statement", "connect"};
    if (fn(ConnectEntry::FileConnectAi, local).steps != withLocal || !fn(ConnectEntry::FileConnectAi, local).localOffer) return false;
    if (fn(ConnectEntry::FileConnectAi, remote).steps != without || fn(ConnectEntry::FileConnectAi, remote).localOffer) return false;
    return fn(ConnectEntry::FileConnectAi, std::nullopt).steps == without;
}

int flowMode() {
    check(flowHolds(connectFlowSteps), "AC-2 one flow, consent first, loopback-only local offer");
    for (const char* h : {"localhost", "::1", "[::1]", "127.0.0.2", "LOCALHOST"})
        check(connectFlowSteps(ConnectEntry::SettingsAiSection, DetectedLocal{h, "m"}).localOffer.has_value(), std::string("loopback ") + h);
    for (const char* h : {"192.168.1.5", "128.0.0.1", "example.invalid"})
        check(!connectFlowSteps(ConnectEntry::SettingsAiSection, DetectedLocal{h, "m"}).localOffer.has_value(), std::string("remote ") + h);
    const Json j = connectFlowToJson(connectFlowSteps(ConnectEntry::SettingsAiSection, DetectedLocal{"127.0.0.1", "qwen-test-model"}));
    check(j["entry"].asString() == "settings_ai_section" && j["steps"].asArray().size() == 3 && j["local_offer"]["host"].asString() == "127.0.0.1",
          "flow JSON");
    // Planted reverted decisions: consent after the connect; a remote host offered as local; no local offer in this flow.
    const FlowFn consentLate = [](ConnectEntry e, const std::optional<DetectedLocal>& d) {
        auto f = connectFlowSteps(e, d);
        f.steps.erase(f.steps.begin());
        f.steps.push_back("consent_statement");
        return f;
    };
    const FlowFn anyHost = [](ConnectEntry e, const std::optional<DetectedLocal>& d) {
        ConnectFlow f;
        f.entry = e;
        f.steps = {"consent_statement"};
        if (d) {
            f.localOffer = d;
            f.steps.push_back("local_offer");
        }
        f.steps.push_back("connect");
        return f;
    };
    const FlowFn noLocal = [](ConnectEntry e, const std::optional<DetectedLocal>&) { return connectFlowSteps(e, std::nullopt); };
    for (const auto& [name, fn] : std::vector<std::pair<std::string, FlowFn>>{
             {"consent after the connect", consentLate}, {"remote host offered as local", anyHost}, {"no local offer in this flow", noLocal}}) {
        const bool caught = !flowHolds(fn);
        std::printf("planted fault (%s): %s\n", name.c_str(), caught ? "caught" : "MISSED");
        check(caught, "planted " + name + " rejected");
    }
    if (failures) return 1;
    std::printf("mg2576_connect_reopen_check flow: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2576_connect_reopen_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "reopen") return reopenMode();
    if (mode == "flow") return flowMode();
    std::printf("usage: mg2576_connect_reopen_check reopen|flow\n");
    return 2;
}
