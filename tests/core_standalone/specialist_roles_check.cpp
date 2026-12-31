// MG-614 Qt-free check: the generation specialists (form, melody, bass, rhythm, orchestrator) run in the AI song
// session per track, each with its MG-611 tool loop and the guard facts of its track, inside the 32-call generation
// budget shared fairly with the six provider-using coordinator roles; every specialist stages its output as proposals
// (nothing applied), the per-role staged counts are recorded, and the song keeps the plan's length (within 10%).
// Edges: default sessions unchanged, disjoint windows, locked track, missing track, offline run.
// Scripted mock provider only (protocol test, not a real model); no network; no benefit is claimed.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/specialist_stage.h"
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

const char* kPlanFull =
    "MGL 1\nCOMPOSITION \"Specialist check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
    "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
    "SECTION OUTRO 8 BARS { TYPE OUTRO; ENERGY 0.3 }\n"
    "HARMONY main { Am | F | C | G }\n"
    "THEME HOOK { MOTIF A4 C5 E5 D5 C5 B4 A4 R; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }\n"
    "TRACK LEAD { ROLE LEAD; THEME HOOK }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER A3..E5 }\n"
    "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO }\n";

const char* kPlanNoDrums =
    "MGL 1\nCOMPOSITION \"No drums\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
    "SECTION VERSE 8 BARS\nSECTION CHORUS 8 BARS\nHARMONY main { Am | F | C | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n";

mgl::Project project(const char* text, const std::string& lockTrack = {}) {
    mgl::Project p;
    auto parsed = mgl::parseText(text);
    if (!parsed.document) {
        std::printf("plan parse failed\n");
        return p;
    }
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (!compiled.composition) {
        std::printf("plan compile failed\n");
        return p;
    }
    p.score = *compiled.composition;
    if (!lockTrack.empty())
        for (auto& t : p.score.tracks)
            if (t.name == lockTrack) t.locked = true;
    return p;
}

int planBars(const mgl::Project& p) {
    int bars = 0;
    for (const auto& s : p.score.sections) bars = std::max(bars, s.startBar + s.bars);
    return bars;
}

// Tool-capable scripted mock: the first turn of a tool loop reads song_summary, every other turn answers with a short
// commentary. Every request is recorded (system prompt, first user turn, tool names).
class RecordingMock : public ai::ModelProvider {
public:
    struct Seen {
        std::string system, user;
        std::set<std::string> tools;
    };
    std::string name() const override { return "specialist-check-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        Seen s;
        s.system = req.system;
        s.user = req.turns.empty() ? std::string() : req.turns.front().text;
        for (const auto& t : req.tools) s.tools.insert(t.name);
        seen.push_back(s);
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        r.isMock = true;
        r.usage = {50, 20, 0, 0, true};
        if (!req.tools.empty() && req.turns.size() == 1) {
            r.toolCalls = {{"c" + std::to_string(seen.size()), "song_summary", Json::object()}};
            r.stopReason = ai::StopReason::ToolUse;
            r.stopReasonRaw = "tool_use";
        } else {
            r.text = R"j({"commentary":"mock commentary (scripted, not a real model)"})j";
            r.stopReason = ai::StopReason::EndTurn;
            r.stopReasonRaw = "end_turn";
        }
        return r;
    }
    std::vector<Seen> seen;
};

std::shared_ptr<RoleToolPolicy> toolPolicy(const mcp::ToolRegistry& registry) {
    auto policy = std::make_shared<RoleToolPolicy>();
    policy->registryTool = mcp::registryToolResolver(registry);
    return policy;
}

std::size_t countEvents(const Coordinator& c, const std::string& role, const std::string& event, const std::string& needle = {}) {
    std::size_t n = 0;
    for (const auto& e : c.log().entries())
        if (e.role == role && e.event == event && (needle.empty() || e.message.find(needle) != std::string::npos)) ++n;
    return n;
}

const std::vector<std::string> kCoordinatorProviderRoles = {kHarmonicAnalystRole, kRhythmicAnalystRole, kMixTextureReviewerRole,
                                                            "music_theorist", "transition_specialist", "independent_critic"};
}  // namespace

MG_TEST_MAIN(specialist_roles_check) {
    const auto registry = mcp::inAppRegistry();
    const auto& specialists = specialistRoles();
    check(specialists.size() == 5, "five specialist roles");
    for (const char* r : {"form_specialist", "melody_specialist", "bass_specialist", "rhythm_specialist", "orchestrator"})
        check(std::find(specialists.begin(), specialists.end(), r) != specialists.end() && isSpecialistRole(r), std::string("specialist ") + r);

    // ---- FR-001 / FR-002: runnable in the proposal stage; the default session is unchanged ----
    for (const auto& r : specialists) check(coordinatorStage(r) == SessionStage::Proposal, "proposal stage: " + r);
    const auto defaults = defaultSessionRoles();
    for (const auto& r : specialists)
        check(std::find(defaults.begin(), defaults.end(), r) == defaults.end(), "default session excludes " + r);
    check(defaults.size() == 8, "default session keeps its 8 roles");
    const auto aiRoles = aiSongSessionRoles();
    check(aiRoles.size() == defaults.size() + specialists.size(), "AI song roles = default + specialists");
    {
        SessionConfig cfg;
        cfg.roles = aiRoles;
        check(!validateSessionConfig(cfg).has_value(), "AI song role list is a valid session");
        const auto order = sessionRoleOrder(cfg);
        auto pos = [&](const std::string& r) { return std::find(order.begin(), order.end(), r) - order.begin(); };
        check(pos("music_theorist") < pos("form_specialist") && pos("orchestrator") < pos("transition_specialist"),
              "specialists run after the theorist and before the transition specialist");
        check(pos("form_specialist") < pos("melody_specialist") && pos("melody_specialist") < pos("bass_specialist") &&
                  pos("bass_specialist") < pos("rhythm_specialist") && pos("rhythm_specialist") < pos("orchestrator"),
              "specialist order follows the task prerequisites");
    }

    // ---- FR-004: deterministic, disjoint per-track windows ----
    {
        auto st = CompositionState::create(project(kPlanFull));
        const auto snap = st.state->current();
        const auto as = assignSpecialists(*snap);
        check(as.size() == 5, "one assignment per specialist");
        std::map<std::string, SpecialistAssignment> by;
        for (const auto& a : as) by[a.role] = a;
        check(by["melody_specialist"].track == "LEAD", "melody -> LEAD");
        check(by["bass_specialist"].track == "BASS", "bass -> BASS");
        check(by["rhythm_specialist"].track == "DRUMS", "rhythm -> DRUMS");
        check(by["orchestrator"].track == "PAD", "orchestrator -> PAD");
        check(by["form_specialist"].track == "ARP" && by["form_specialist"].section == "OUTRO", "form -> ARP in the last section");
        std::set<std::string> windows;
        for (const auto& a : as)
            if (!a.track.empty()) check(windows.insert(a.track + "/" + a.section).second, "disjoint window " + a.track + "/" + a.section);
        const auto again = assignSpecialists(*snap);
        bool same = again.size() == as.size();
        for (std::size_t i = 0; same && i < as.size(); ++i) same = again[i].track == as[i].track && again[i].section == as[i].section;
        check(same, "assignment is deterministic");
        // guard facts
        const Json f = specialistGuardFacts(*snap, by["melody_specialist"]);
        check(f["label"].asString() == "guards, not quality judgements", "guard facts are labelled as guards");
        check(f["notes"].asInt() > 0 && f["range"].asInt() >= 0 && f["song_bars"].asInt() == 24 && f["plan_bars"].asInt() == 24,
              "melody guard facts measured");
        for (const char* k : {"low", "high", "stepwise_share", "interval_entropy", "strong_beat_chord_tones", "register_overlap", "bars_covered"})
            check(f.contains(k), std::string("guard fact present: ") + k);
        const Json d = specialistGuardFacts(*snap, by["rhythm_specialist"]);
        check(d["strong_beat_chord_tones"].isNull() && d["register_overlap"].isNull(), "drum facts skip pitched guards");
    }

    // ---- acceptance: mocked AI song run ----
    {
        auto proj = project(kPlanFull);
        const int bars = planBars(proj);
        auto st = CompositionState::create(proj);
        auto& cs = *st.state;
        RecordingMock mock;
        SessionConfig cfg;
        cfg.roles = aiRoles;
        cfg.provider = &mock;
        cfg.tools = toolPolicy(registry);
        cfg.budget.maxSteps = 16;
        cfg.budget.providerCallsPerSession = 32;
        Coordinator coord(cs, cfg);
        const auto status = coord.run();
        check(status == SessionStatus::Completed, "session completes (" + sessionStatusName(status) + ")");
        check(coord.usage().providerCalls <= 32 && static_cast<int>(mock.seen.size()) <= 32, "provider calls within the 32-call budget");
        check(cs.current()->sequence == 1, "nothing applied without approval");
        check(countEvents(coord, "melody_specialist", "note", "score of the new theme HOOK: ") == 1 &&
                  countEvents(coord, "melody_specialist", "note", " (model estimate, not listening)") == 1,
              "MG-2370: the run log says what the melody candidate's score is");
        for (const auto& r : kCoordinatorProviderRoles) check(countEvents(coord, r, "start") == 1, "coordinator role still runs: " + r);
        check(countEvents(coord, "revision_specialist", "start") == 1, "revision specialist still runs");
        const auto staged = coord.stagedByRole();
        for (const auto& r : coord.roleOrder())
            if (r != kReviewerRole) check(staged.count(r) == 1, "staged count recorded for " + r);
        for (const auto& r : specialists) {
            check(countEvents(coord, r, "start") == 1, "specialist runs once: " + r);
            check(countEvents(coord, r, "tools", "tool loop offered") == 1, "tool loop offered: " + r);
            check(countEvents(coord, r, "note", "guard facts") == 1, "guard facts logged: " + r);
            check(staged.count(r) && staged.at(r) >= 1, "specialist staged a proposal: " + r);
            bool asked = false;
            for (const auto& s : mock.seen)
                if (s.user.find("\"role\":\"" + r + "\"") != std::string::npos && s.user.find("guard_facts") != std::string::npos &&
                    s.user.find("\"track\":") != std::string::npos && s.tools.count("song_propose_change") == 1)
                    asked = true;
            check(asked, "request with track, guard facts and tools: " + r);
        }
        for (const auto& p : coord.proposals())
            if (p.status == ProposalStatus::Staged) check(p.request.author == p.role, "staged proposal authored by its role");
        check(countEvents(coord, kCoordinatorRole, "note", "staged per role") == 1, "run log line with the per-role staged counts");
        check(coord.toJson()["staged_by_role"].isObject(), "report holds staged_by_role");
        const int songBars = planBars(cs.current()->project);
        check(songBars * 10 >= bars * 9 && songBars * 10 <= bars * 11, "song length within 10% of the plan");
        std::printf("mocked AI song run (scripted mock, not a real model): %d provider calls, %d bars of %d planned; staged:",
                    coord.usage().providerCalls, songBars, bars);
        for (const auto& [r, n] : staged) std::printf(" %s=%d", r.c_str(), n);
        std::printf("\n");
    }

    // ---- edges: locked track, missing track, offline ----
    {
        auto st = CompositionState::create(project(kPlanFull, "BASS"));
        SessionConfig cfg;
        cfg.roles = aiRoles;
        Coordinator coord(*st.state, cfg);
        coord.run();
        check(coord.stagedByRole()["bass_specialist"] == 0, "locked BASS: nothing staged for the bass specialist");
        for (const auto& p : coord.proposals())
            if (p.role == "bass_specialist") check(p.status != ProposalStatus::Staged, "locked bass proposal not staged");
        check(st.state->current()->sequence == 1, "locked run applies nothing");
    }
    {
        auto st = CompositionState::create(project(kPlanNoDrums));
        const auto as = assignSpecialists(*st.state->current());
        for (const auto& a : as)
            if (a.role == "rhythm_specialist") check(a.track.empty() && !a.reason.empty(), "no drum track: rhythm has no track and a reason");
        SessionConfig cfg;
        cfg.roles = aiRoles;
        Coordinator coord(*st.state, cfg);
        coord.run();
        check(countEvents(coord, "rhythm_specialist", "note", "no track") == 1, "no drum track noted in the run log");
        check(coord.stagedByRole()["rhythm_specialist"] == 0, "no drum track: nothing staged for rhythm");
    }
    {
        auto st = CompositionState::create(project(kPlanFull));
        SessionConfig cfg;
        cfg.roles = aiRoles;  // no provider: offline
        Coordinator coord(*st.state, cfg);
        check(coord.run() == SessionStatus::Completed, "offline session completes");
        check(coord.usage().providerCalls == 0, "offline: no provider call");
        for (const auto& r : specialists) check(coord.stagedByRole()[r] >= 1, "offline specialist still stages: " + r);
    }
    {  // US2/AC2: a small budget runs out before the specialists; the switch to offline is logged, never silent
        auto st = CompositionState::create(project(kPlanFull));
        RecordingMock mock;
        SessionConfig cfg;
        cfg.roles = aiRoles;
        cfg.provider = &mock;
        cfg.tools = toolPolicy(registry);
        cfg.budget.providerCallsPerSession = 4;
        Coordinator coord(*st.state, cfg);
        coord.run();
        check(coord.usage().providerCalls <= 4 && mock.seen.size() <= 4, "small budget respected");
        bool announced = false;
        for (const auto& e : coord.log().entries())
            announced = announced || (e.event == "budget" && e.message.find("later roles run offline") != std::string::npos);
        check(announced, "budget exhaustion announced in the run log");
        for (const auto& r : specialists) check(coord.stagedByRole()[r] >= 1, "offline after the budget, still stages: " + r);
    }
    {  // default session unchanged: no specialist runs and no staged-per-role line
        auto st = CompositionState::create(project(kPlanFull));
        Coordinator coord(*st.state, {});
        coord.run();
        for (const auto& r : specialists) check(countEvents(coord, r, "start") == 0, "default session does not run " + r);
        check(countEvents(coord, kCoordinatorRole, "note", "staged per role") == 0, "default session log unchanged");
    }

    if (failures) return 1;
    std::printf("specialist_roles_check: OK\n");
    return 0;
}
