// Reserve lane, unfrozen build (owner 2026-12-09 23:09 EST, "Both T1 and T2 (Recommended)"; MIDI-lane 2x2 study, never
// RC1): the per-request role output token cap (SessionConfig::roleMaxTokens / ProviderBudget::roleMaxTokens) and the role
// tool turns (RoleToolPolicy::maxTurnsPerRole) of the coordinator. Qt-free; scripted mock providers only, nothing sent.
// Checks: 0 and 400 give byte-identical requests (same request hashes, the literal caps 400/400/600); a tool call that
// needs 1200 output tokens fits at 1500 and is cut off at 400; the melody specialist keeps 600 below 600; the session
// config refuses values outside 0 or 400..4096; the tool loop offer follows the policy's turns.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kPlan = "MGL 1\nCOMPOSITION \"Token check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

mgl::Project project() {
    mgl::Project p;
    p.plan = *mgl::parseText(kPlan).document;
    p.score = *mgl::compile(p.plan).composition;
    return p;
}

// Records every request. With `toolTokens` > 0 the first turn of a tool loop answers with one song_summary call that
// needs toolTokens output tokens: a smaller maxTokens cuts it off (typed truncation, the whole limit spent); every
// other request gets an end turn with an empty JSON object.
class Recorder : public ai::ModelProvider {
public:
    Recorder(ai::ProviderCapabilities caps, int toolTokens) : caps_(caps), toolTokens_(toolTokens) {}
    std::string name() const override { return "token-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return caps_; }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        seen.push_back(r);
        ai::StructuredResponse out;
        out.providerName = name();
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.usage = {50, 20, 0, 0, true};
        out.stopReason = ai::StopReason::EndTurn;
        out.stopReasonRaw = "end_turn";
        const bool followUp = !r.turns.empty() && !r.turns.back().toolResults.empty();
        bool offersSummary = false;
        for (const auto& t : r.tools) offersSummary = offersSummary || t.name == "song_summary";
        if (toolTokens_ > 0 && offersSummary && !followUp) {
            if (r.maxTokens < toolTokens_) {
                ++truncated;
                out.ok = false;
                out.usage.outputTokens = r.maxTokens;
                out.stopReason = ai::StopReason::MaxTokens;
                out.stopReasonRaw = "max_tokens";
                out.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "response.truncated", "scripted: the tool call did not fit", 200);
                return out;
            }
            ++fitted;
            out.usage.outputTokens = toolTokens_;
            out.toolCalls = {ai::ToolCall{"c" + std::to_string(seen.size()), "song_summary", Json::object()}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
            return out;
        }
        out.text = "{}";
        return out;
    }
    std::vector<ai::StructuredRequest> seen;
    int truncated = 0, fitted = 0;

private:
    ai::ProviderCapabilities caps_;
    int toolTokens_;
};

ai::ProviderCapabilities noTools() {
    auto c = ai::localCompatibleCapabilities(false);
    c.toolUse = false;
    return c;
}

struct Run {
    std::vector<std::string> hashes;   // request hash of every request, in order
    std::map<std::string, int> maxTok;  // role -> maxTokens of its first request
    std::vector<std::string> toolLog;   // "tools" run-log messages
    int truncated = 0, fitted = 0, sends = 0;
};

Run runSession(const std::vector<std::string>& roles, int roleMaxTokens, std::shared_ptr<const RoleToolPolicy> tools, ai::ProviderCapabilities caps,
               int toolTokens = 0, int callsPerSession = 4) {
    auto st = CompositionState::create(project());
    Recorder rec(caps, toolTokens);
    SessionConfig cfg;
    cfg.roles = roles;
    cfg.provider = &rec;
    cfg.model = "claude-opus-5-5";
    cfg.tools = std::move(tools);
    cfg.roleMaxTokens = roleMaxTokens;
    cfg.budget.providerCallsPerRole = 1;
    cfg.budget.providerCallsPerSession = callsPerSession;
    Coordinator coord(*st.state, cfg);
    coord.run();
    Run r;
    if (rec.seen.empty()) {  // diagnostics for a session that consulted nobody
        std::printf("note: no request sent; error '%s'\n", coord.error().c_str());
        for (const auto& e : coord.log().entries()) std::printf("  log %s %s: %s\n", e.role.c_str(), e.event.c_str(), e.message.c_str());
    }
    for (const auto& q : rec.seen) {
        r.hashes.push_back(ai::requestHash(q));
        // The specialists' commentary requests carry no role label: name them by their system prompt.
        std::string who = q.role;
        if (who.empty() && q.system.rfind("You are the Bass specialist", 0) == 0) who = "bass_specialist";
        if (who.empty() && q.system.rfind("You are the Melody specialist", 0) == 0) who = "melody_specialist";
        if (!r.maxTok.count(who)) r.maxTok[who] = q.maxTokens;
    }
    for (const auto& e : coord.log().entries())
        if (e.event == "tools") r.toolLog.push_back(e.role + ": " + e.message);
    r.truncated = rec.truncated;
    r.fitted = rec.fitted;
    r.sends = static_cast<int>(rec.seen.size());
    return r;
}
}  // namespace

MG_TEST_MAIN(role_token_settings_check) {
    const std::vector<std::string> roles{"bass_specialist", "music_theorist", "melody_specialist"};

    // ---- defaults: 0 and 400 send byte-identical requests with the literal caps ----
    {
        const Run zero = runSession(roles, 0, nullptr, noTools(), 0, 8);
        const Run four = runSession(roles, 400, nullptr, noTools(), 0, 8);
        check(zero.sends >= 3, "defaults: each of the three roles sent a request (got " + std::to_string(zero.sends) + ")");
        check(zero.hashes == four.hashes, "defaults: --role-max-tokens 400 gives the same request hashes as no setting");
        check(zero.maxTok.count("bass_specialist") && zero.maxTok.at("bass_specialist") == 400, "defaults: specialist literal 400");
        check(zero.maxTok.count("music_theorist") && zero.maxTok.at("music_theorist") == 400, "defaults: theorist literal 400");
        // In the coordinator session the melody specialist consults the provider through the shared specialist commentary
        // (literal 400); its 600 request is the melody hooks generator's (melody_specialist.cpp), covered at the end.
        check(zero.maxTok.count("melody_specialist") && zero.maxTok.at("melody_specialist") == 400, "defaults: melody specialist commentary 400");
        auto policy = std::make_shared<RoleToolPolicy>();
        const Run tz = runSession(roles, 0, policy, ai::claudeCapabilities(), 0, 16);
        const Run t4 = runSession(roles, 400, policy, ai::claudeCapabilities(), 0, 16);
        check(!tz.hashes.empty() && tz.hashes == t4.hashes, "defaults with tool loops: 400 gives the same request hashes as no setting");
    }
    // ---- a raised cap: every literal-capped role asks for it ----
    {
        const Run big = runSession(roles, 1500, nullptr, noTools(), 0, 8);
        for (const auto& r : roles)
            check(big.maxTok.count(r) && big.maxTok.at(r) == 1500, "1500: " + r + " asks for 1500 output tokens");
        const Run mid = runSession(roles, 500, nullptr, noTools(), 0, 8);
        check(mid.maxTok.count("bass_specialist") && mid.maxTok.at("bass_specialist") == 500, "500: specialist asks for 500");
        check(mid.maxTok.count("melody_specialist") && mid.maxTok.at("melody_specialist") == 500, "500: melody specialist commentary asks for 500");
    }
    // ---- a tool call that needs about 1200 output tokens fits at 1500 and is cut off at 400 ----
    {
        auto policy = std::make_shared<RoleToolPolicy>();
        const Run fits = runSession({"music_theorist"}, 1500, policy, ai::claudeCapabilities(), 1200, 8);
        check(fits.fitted >= 1 && fits.truncated == 0, "1500: the 1200-token tool call fits");
        check(fits.sends >= 2, "1500: the loop continued after the tool call (follow-up turn sent)");
        check(fits.maxTok.count("music_theorist") && fits.maxTok.at("music_theorist") == 1500, "1500: the loop's first turn asks for 1500");
        const Run cut = runSession({"music_theorist"}, 400, policy, ai::claudeCapabilities(), 1200, 8);
        check(cut.truncated >= 1 && cut.fitted == 0, "400: the 1200-token tool call is cut off");
        check(cut.maxTok.count("music_theorist") && cut.maxTok.at("music_theorist") == 400, "400: the loop's first turn asks for 400");
    }
    // ---- tool turns: the loop offer follows the policy (within the session's calls) ----
    {
        for (int turns : {2, 4, 6, 8}) {
            auto policy = std::make_shared<RoleToolPolicy>();
            policy->maxTurnsPerRole = turns;
            const Run r = runSession({"music_theorist"}, 0, policy, ai::claudeCapabilities(), 0, 16);
            bool offered = false;
            for (const auto& m : r.toolLog)
                offered = offered || m.find("tool loop offered: up to " + std::to_string(turns) + " provider call(s)") != std::string::npos;
            check(offered, "turns " + std::to_string(turns) + ": the tool loop is offered up to " + std::to_string(turns) + " calls");
        }
        // Reserve lane quality options (owner 2026-12-10 "Go bigger"): up to 32 turns, still within the session's calls.
        for (int turns : {16, 32}) {
            auto policy = std::make_shared<RoleToolPolicy>();
            policy->maxTurnsPerRole = turns;
            const Run r = runSession({"music_theorist"}, 0, policy, ai::claudeCapabilities(), 0, 32);
            bool offered = false;
            for (const auto& m : r.toolLog)
                offered = offered || m.find("tool loop offered: up to " + std::to_string(turns) + " provider call(s)") != std::string::npos;
            check(offered, "turns " + std::to_string(turns) + ": the tool loop is offered up to " + std::to_string(turns) + " calls");
        }
        RoleToolPolicy clamp;
        check(clamp.turns() == kDefaultRoleToolTurns && kMaxRoleToolTurns == 32, "turns: default 4, upper bound 32");
        clamp.maxTurnsPerRole = 33;
        check(clamp.turns() == 32, "turns: 33 is clamped to 32");
        clamp.maxTurnsPerRole = 1;
        check(clamp.turns() == 2, "turns: 1 is clamped to 2");
    }
    // ---- the session config refuses out-of-range caps ----
    {
        SessionConfig c;
        c.roles = {"music_theorist"};
        for (int ok : {0, 400, 1500, 4096}) {
            c.roleMaxTokens = ok;
            check(!validateSessionConfig(c), "config accepts roleMaxTokens " + std::to_string(ok));
        }
        for (int bad : {-1, 1, 399, 4097, 100000}) {
            c.roleMaxTokens = bad;
            const auto why = validateSessionConfig(c);
            check(why && why->find("roleMaxTokens") != std::string::npos, "config refuses roleMaxTokens " + std::to_string(bad));
        }
    }
    // ---- roleRequestMaxTokens itself ----
    {
        ProviderBudget b;
        b.maxOutputTokens = 1024;
        check(roleRequestMaxTokens(b, 400) == 400 && roleRequestMaxTokens(b, 600) == 600, "no setting: the literals");
        b.maxOutputTokens = 300;
        check(roleRequestMaxTokens(b, 400) == 300, "no setting: bounded by the budget as before");
        b.roleMaxTokens = 2000;
        check(roleRequestMaxTokens(b, 400) == 2000 && roleRequestMaxTokens(b, 600) == 2000, "set above the literal: the setting");
        b.roleMaxTokens = 400;
        b.maxOutputTokens = 1024;
        check(roleRequestMaxTokens(b, 600) == 600, "set at or below the literal: the literal");
    }

    if (failures) return 1;
    std::printf("role_token_settings_check: OK\n");
    return 0;
}
