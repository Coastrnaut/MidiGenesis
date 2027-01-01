// MG-1313 Qt-free check (orchestration.role_run_limits): what a person saved for a role holds in a run. A role that is saved as
// offline, with 0 requests or with another AI sends nothing; the saved number of requests and the saved length of an answer hold in
// every request, tool turns included; a role without saved settings asks as before. The AI is a stand-in that keeps each request.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Limits\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
    "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
    "HARMONY main { Am | F | C | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n";

struct Sent {
    std::string role, system, text;
    int maxTokens = 0;
    bool operator==(const Sent&) const = default;
};

// Answers with a role's short JSON answer. With `tools` it reports tool use and asks for a tool in each turn that offers one.
class StandIn final : public ai::ModelProvider {
public:
    explicit StandIn(bool tools, int maxOutput = 0) : tools_(tools), maxOutput_(maxOutput) {}
    std::string name() const override { return "recording-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::localCompatibleCapabilities(false);
        c.toolUse = tools_;
        c.maxOutputTokens = maxOutput_;
        return c;
    }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        sent.push_back({req.role, req.system, req.turns.empty() ? std::string() : req.turns.front().text, req.maxTokens});
        ai::StructuredResponse r;
        r.isMock = r.ok = true;
        r.providerName = name();
        r.usage = {20, 7, 0, 0, true};
        if (tools_ && !req.tools.empty()) {
            r.stopReason = ai::StopReason::ToolUse;
            r.stopReasonRaw = "tool_use";
            r.toolCalls.push_back({"call-" + std::to_string(sent.size()), req.tools.front().name, Json::object()});
            return r;
        }
        r.text = R"({"commentary":"Checked the song."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    int of(const std::string& role) const {
        return static_cast<int>(std::count_if(sent.begin(), sent.end(), [&](const Sent& s) { return s.role == role; }));
    }
    std::vector<Sent> sent;

private:
    bool tools_;
    int maxOutput_;
};

bool run(StandIn& ai, const RoleRunLimits& limits, std::vector<RunLogEntry>* log = nullptr) {
    auto parsed = mgl::parseText(kPlan);
    if (!parsed.document) return false;
    mgl::Project p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (!compiled.composition) return false;
    p.score = *compiled.composition;
    auto st = CompositionState::create(std::move(p));
    if (!st.state) return false;
    SessionConfig cfg;
    cfg.roles = aiSongSessionRoles();
    cfg.budget.providerCallsPerSession = 32;
    cfg.budget.outputTokensPerSession = 65536;
    cfg.provider = &ai;
    cfg.roleLimits = limits;
    if (ai.capabilities().toolUse) cfg.tools = std::make_shared<RoleToolPolicy>();
    if (validateSessionConfig(cfg)) return false;
    Coordinator c(*st.state, cfg);
    c.run();
    if (log) *log = c.log().entries();
    return true;
}

const std::string kBass = "bass_specialist";
RoleRunLimits only(RoleRunLimit l) { return {{kBass, std::move(l)}}; }
StoredRoleConfiguration saved(const std::string& role, const std::string& profile, int requests, int tokens) {
    StoredRoleConfiguration s;
    s.config.role = role;
    s.config.providerProfile = profile;
    s.config.budget = {requests, tokens};
    return s;
}
}  // namespace

MG_TEST_MAIN(role_run_limits_check) {
    StandIn asBefore(false);
    check(run(asBefore, {}), "a run without saved settings");
    check(asBefore.of(kBass) == 1, "without saved settings the bass asks once");
    {
        // Settings of a role that isn't in the run change no request.
        StandIn ai(false);
        check(run(ai, {{"lead_composer", {true, kRoleOfflineSet, 0, 0}}}), "a run with settings of another role");
        check(ai.sent == asBefore.sent, "the requests are the same");
    }
    {
        StandIn ai(false);
        std::vector<RunLogEntry> log;
        check(run(ai, only({true, kRoleOfflineSet, 0, 0}), &log), "a run with the bass offline");
        check(ai.of(kBass) == 0, "an offline role sends nothing");
        check(ai.sent.size() + 1 == asBefore.sent.size(), "the other roles ask as before");
        check(std::any_of(log.begin(), log.end(), [](const RunLogEntry& e) { return e.role == kBass && e.message.find("set_offline") != std::string::npos; }),
              "the run log names the role and the reason");
    }
    {
        StandIn ai(false);
        check(run(ai, only({false, {}, 1, 512})), "a run with 512 output tokens");
        check(ai.of(kBass) == 1, "the bass asks");
        for (const Sent& s : ai.sent)
            if (s.role == kBass) check(s.maxTokens == 512, "its request asks for 512, not " + std::to_string(s.maxTokens));
    }
    {
        StandIn ai(false, 1500);
        check(run(ai, only({false, {}, 1, 2000})), "a run with 2,000 output tokens and a connection of 1,500");
        for (const Sent& s : ai.sent)
            if (s.role == kBass) check(s.maxTokens == 1500, "the connection's 1500 holds, not " + std::to_string(s.maxTokens));
    }
    {
        StandIn free(true), two(true), one(true), none(true);
        check(run(free, {}) && free.of(kBass) > 2, "with tools the bass takes more than 2 turns: " + std::to_string(free.of(kBass)));
        check(run(two, only({false, {}, 2, 512})) && two.of(kBass) == 2, "2 requests hold in a tool loop: " + std::to_string(two.of(kBass)));
        for (const Sent& s : two.sent)
            if (s.role == kBass) check(s.maxTokens <= 512, "a tool turn asks for " + std::to_string(s.maxTokens));
        check(run(one, only({false, {}, 1, 0})) && one.of(kBass) == 1, "1 request is a single request: " + std::to_string(one.of(kBass)));
        check(run(none, only({true, kRoleOfflineNoRequests, 0, 0})) && none.of(kBass) == 0, "0 requests: nothing is sent");
    }
    {
        const std::string mine = "pp_00112233aabbccdd", other = "pp_aabbccddeeff0011";
        const auto l = runLimitsFor({saved("lead_composer", "offline", 0, 0), saved(kBass, mine, 2, 512), saved("form_specialist", other, 3, 0),
                                     saved("orchestrator", mine, 0, 0)},
                                    mine);
        check(l.at("lead_composer").offline && l.at("lead_composer").reason == kRoleOfflineSet, "saved as offline");
        check(l.at(kBass) == RoleRunLimit{false, {}, 2, 512}, "saved for the AI of the run");
        check(l.at("form_specialist").offline && l.at("form_specialist").reason == kRoleOfflineOtherAi, "saved with another AI");
        check(l.at("orchestrator").offline && l.at("orchestrator").reason == kRoleOfflineNoRequests, "saved with 0 requests");
        check(runLimitsFor({saved(kBass, mine, 2, 512)}, "").at(kBass).reason == kRoleOfflineOtherAi, "an unknown AI counts as another one");
        {  // FR-009: only another model of the same connection, or another connection too: both names are said.
            auto old = saved(kBass, other, 2, 0);
            old.config.model = "model-a";
            const auto m = runLimitsFor({old}, mine, "model-b");
            check(m.at(kBass).offline && m.at(kBass).reason == kRoleOfflineOtherModel, "saved with another model");
            check(roleOfflineText(m.at(kBass)) == "saved for model-a; this run uses model-b. Choose the AI again in Role settings to use it", "both models are named");
            check(runLimitsFor({old}, mine, "model-a").at(kBass).reason == kRoleOfflineOtherAi, "the same name at another address");
            check(!runLimitsFor({old}, other, "model-b").at(kBass).offline, "the connection decides, not the name");
        }
        const auto s = stricterLimits(l, {{kBass, {false, {}, 5, 256}}, {"rhythm_specialist", {true, kRoleOfflineHandedOver, -1, 0}}});
        check(s.at(kBass) == RoleRunLimit{false, {}, 2, 256}, "the lower number of each");
        check(s.at("rhythm_specialist").offline && s.at("lead_composer").offline, "offline in one of the two is offline");
        check(offlineRolesText(l, {"lead_composer", kBass, "form_specialist"}).find("another AI") != std::string::npos, "the text names the reason");
        check(offlineRolesText({}, {kBass}).empty(), "no text without settings");
    }
    {  // Reading 25, finding 1: a resumed run uses the stored answer of a role that is offline by now, and an answer it can't take up stops nothing.
        for (const bool readable : {true, false}) {
            auto parsed = mgl::parseText(kPlan);
            mgl::Project p;
            p.plan = *parsed.document;
            p.score = *mgl::compile(p.plan).composition;
            auto st = CompositionState::create(std::move(p));
            StandIn ai(false);
            int asked = 0;
            SessionConfig cfg;
            cfg.roles = aiSongSessionRoles();
            cfg.budget.providerCallsPerSession = 32;
            cfg.budget.outputTokensPerSession = 65536;
            cfg.provider = &ai;
            cfg.roleLimits = only({true, kRoleOfflineSet, 0, 0});
            cfg.resumed = true;
            cfg.storedRequest = [](const std::string& role, int, int review) -> std::optional<StoredRequest> {
                if (role != kBass || review != 1) return std::nullopt;
                return StoredRequest{false, 512, 1, 1, true};
            };
            cfg.recorder = [&](std::string_view role, ai::ModelProvider& provider, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools,
                               const ai::ToolLoopOptions& opts) {
                if (role != kBass) return ai::runToolLoop(provider, req, tools, opts);
                ++asked;
                check(opts.storedOnly, "the runner is told to send nothing");
                check(!provider.send(req).ok, "and its model sends nothing whatever happens");
                ai::ToolLoopResult r;
                r.ok = readable;
                if (!readable) {
                    r.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "ws.store.busy", "busy");
                    return r;
                }
                r.text = R"({"commentary":"Checked the song."})";
                r.stopReason = ai::StopReason::EndTurn;
                r.replayedTurns = 1;
                r.answeredBy = ai::AnsweredBy{"model-a", "claude"};
                return r;
            };
            Coordinator c(*st.state, cfg);
            c.run();
            check(asked == 1 && ai.of(kBass) == 0, "the stored answer is asked for once, the model never");
            check(c.status() == SessionStatus::Completed, "the run goes on to its end");
            const auto& all = c.roleOutcomes();
            // MG-4765: the mix reviewer's bass check counts under the bass's name too; this is the bass's own step.
            const auto bass = std::find_if(all.begin(), all.end(), [](const RoleOutcome& o) { return o.role == kBass && o.stage == sessionStageName(SessionStage::Proposal); });
            check(bass != all.end() && (bass->source != "offline") == readable, "the answer counts as the model's, or its absence is named");
            check(bass != all.end() && bass->fallback == !readable, "and only then as a fallback");
        }
    }
    if (failures) return 1;
    std::printf("role_run_limits_check: OK\n");
    return 0;
}
