// MG-4315: with track names withheld, no route on which the program withholds them sends a track's name: the roles of a session with
// and without tools, the rounds of a critique, and the marked region of AI Regenerate, Vary and Revise.
//   withheld_names_routes_check      core.withheld_names_routes
// Offline: a scripted stand-in keeps every request behind the program's own privacy layer. No network, no real model.
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/orchestration/state.h"

namespace {

using mg::Json;
namespace ai = mg::ai;
namespace orch = mg::orch;

int failures = 0;
bool show = false;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

struct Named {
    const char* what;
    std::string name, other;
    std::vector<std::string> never;  // pieces that may not leave
};
const std::vector<Named> kNamed = {
    {"a line break", "Mio\nCantante", "BASS", {"cantante"}},
    {"a tab", "Zwei\tGitarren", "BASS", {"gitarren"}},
    {"letters that are not UTF-8", "Fl\xF6te Zauberei", "BASS", {"zauberei"}},
    {"two letters", "Qx", "Zj", {"qx", "zj"}},
    {"a name in another name", "Quintette", "Quintette Obscura", {"quintette", "obscura"}},
};

mg::mgl::Project songOf(const Named& n, bool locked) {
    const char* plan = "MGL 1\nCOMPOSITION \"Probe\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | G | F | C }\n"
                       "THEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
    mg::mgl::Project p;
    p.plan = *mg::mgl::parseText(plan).document;
    p.score = *mg::mgl::compile(p.plan).composition;
    for (auto& t : p.plan.tracks) t.name = t.name == "MEL" ? n.name : n.other;
    for (auto& t : p.score.tracks) t.name = t.name == "MEL" ? n.name : n.other;
    p.score.tracks[0].locked = locked;
    // Notes that the critic objects to, so that the roles have findings to speak of.
    for (std::size_t i = 0; i < p.score.tracks[1].notes.size(); i += 3) p.score.tracks[1].notes[i].pitch += 1;
    return p;
}

// Keeps what it gets. With tools it reads the song with every tool that is offered, one after the other.
class Receiver final : public ai::ModelProvider {
public:
    bool tools = false;
    int calls = 0;
    std::string sent, answers;  // everything; what the tools answered
    std::string name() const override { return "receiver-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::localCompatibleCapabilities(false);
        c.toolUse = tools;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++calls;
        sent += "\n== request\n" + r.system;
        for (const auto& t : r.turns) {
            sent += "\n" + t.text;
            for (const auto& c : t.toolCalls) sent += "\n" + c.input.dump();
            for (const auto& x : t.toolResults) sent += "\n" + x.content, answers += x.content + "\n";
        }
        ai::StructuredResponse out;
        out.ok = out.isMock = true;
        out.model = r.model;
        out.usage = {10, 5, 0, 0, true};
        out.stopReason = ai::StopReason::EndTurn;
        out.text = "{}";
        if (!tools || r.tools.empty() || r.turns.size() > 1) return out;
        out.stopReason = ai::StopReason::ToolUse;
        for (const auto& t : r.tools) {
            Json in = Json::object();
            if (t.name == "song_notes") {
                in["track"] = Json("lead 1");
                in["from_bar"] = Json(1);
                in["to_bar"] = Json(2);
            } else if (t.name == "song_harmony") {
                in["from_bar"] = Json(1);
                in["to_bar"] = Json(2);
            } else if (t.name == "song_metrics") {
                in["family"] = Json("playing");
            } else if (t.name == "lane_info") {
                in["lane"] = Json("");
            } else if (t.name != "song_summary" && t.name != "song_sections" && t.name != "song_plan" && t.name != "song_motifs") {
                continue;
            }
            if (out.toolCalls.size() < 8) out.toolCalls.push_back({"c" + std::to_string(out.toolCalls.size()), t.name, in});
        }
        return out;
    }
};

// The first piece of a name that left as a word of its own, with what stands around it.
std::string leaked(const std::string& sent, const Named& n) {
    const std::string all = lower(sent);
    const auto word = [&](std::size_t i) { return i < all.size() && std::isalnum(static_cast<unsigned char>(all[i])); };
    for (const auto& piece : n.never)
        for (std::size_t at = all.find(piece); at != std::string::npos; at = all.find(piece, at + 1))
            if (!(at > 0 && word(at - 1)) && !word(at + piece.size())) return sent.substr(at > 60 ? at - 60 : 0, 100 + piece.size());
    return {};
}

void report(const std::string& route, const Named& n, const Receiver& r) {
    check(r.calls > 0, route + ", " + n.what + ": no request came");
    if (const std::string left = leaked(r.sent, n); !left.empty()) check(false, route + ", " + n.what + ": ..." + left + "...");
}

void roles(const Named& n, bool tools, bool locked) {
    auto st = orch::CompositionState::create(songOf(n, locked));
    check(st.state != nullptr, "the song is a version");
    if (!st.state) return;
    for (const std::string& role : orch::defaultSessionRoles()) {
        Receiver receiver;
        receiver.tools = tools;
        ai::PrivacyFilteredProvider filter(receiver, ai::PrivacyPolicy{});
        orch::SessionConfig cfg;
        cfg.roles = {role};
        cfg.provider = &filter;
        cfg.model = "mock-model";
        if (tools) cfg.tools = std::make_shared<orch::RoleToolPolicy>();
        orch::Coordinator coordinator(*st.state, cfg);
        coordinator.run();
        if (receiver.calls > 0) report("role " + role + (tools ? " with tools" : "") + (locked ? ", locked track" : ""), n, receiver);
    }
}

// The switch "Share track names" on: the tools of a role name the tracks as they did before MG-4315's change, short and unusual
// names too, and a long name stays cut. The setting is only in the privacy layer; nothing else tells the tools.
void sharedRoles() {
    const std::string longName = "Wobblington " + std::string(60, 'w') + " Zauberei";
    for (const auto& [name, shown] : {std::pair<std::string, std::string>{"Qx", "\"name\":\"Qx\""}, {"Mio\nCantante", "\"name\":\"Mio Cantante"}, {longName, "\"name\":\"Wobblington w"}})
        for (const bool known : {true, false}) {  // without a privacy layer nobody knows the setting: withheld
            auto st = orch::CompositionState::create(songOf({"", name, "BASS", {}}, false));
            if (!st.state) return check(false, "the song is a version");
            Receiver receiver;
            receiver.tools = true;
            ai::PrivacyPolicy share;
            share.shareTrackNames = true;
            ai::PrivacyFilteredProvider filter(receiver, share);
            orch::SessionConfig cfg;
            cfg.roles = {"harmonic_analyst"};
            cfg.provider = known ? static_cast<ai::ModelProvider*>(&filter) : &receiver;
            cfg.model = "mock-model";
            cfg.tools = std::make_shared<orch::RoleToolPolicy>();
            orch::Coordinator coordinator(*st.state, cfg);
            coordinator.run();
            const bool there = receiver.answers.find(shown) != std::string::npos;
            if (show) std::printf("== shared %d, %s\n%s\n", known, shown.c_str(), receiver.sent.c_str());
            check(!receiver.answers.empty(), "the role reads the song with its tools");
            check(there == known, "track names " + std::string(known ? "shared: missing " : "not shared: left ") + shown + " in " + receiver.answers.substr(0, 400));
            check(lower(receiver.sent).find("zauberei") == std::string::npos, "a long name is cut");
        }
}

void critique(const Named& n) {
    auto st = orch::CompositionState::create(songOf(n, false));
    if (!st.state) return;
    Receiver receiver;
    ai::PrivacyFilteredProvider filter(receiver, ai::PrivacyPolicy{});
    orch::IterationOptions o;
    o.provider = &filter;
    o.model = "mock-model";
    (void)orch::iterateCritique(*st.state->current(), o);
    report("critique rounds", n, receiver);
}

void region(const Named& n) {
    const auto p = songOf(n, true);
    for (const bool all : {false, true}) {
        orch::RegionInstruction in;
        in.text = "Make it calmer";
        in.fromBar = 1;
        in.toBar = 2;
        if (!all) in.tracks = {n.name, n.other};
        const auto payload = orch::instructionPayload(p.score, in, "v1");
        check(payload.ok(), "the region's payload is made: " + (payload.ok() ? std::string() : payload.error().message));
        if (!payload.ok()) return;
        Receiver receiver;
        ai::PrivacyFilteredProvider filter(receiver, ai::PrivacyPolicy{});
        ai::StructuredRequest req;
        req.model = "mock-model";
        Json j = Json::object();
        j["region"] = payload.value().payload;
        req.turns.push_back({"user", j.dump(), {}, {}});
        req.songTracks = ai::songTrackAliases(p.score);
        (void)filter.send(req);
        report(all ? "region, every track" : "region, chosen tracks", n, receiver);
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(withheld_names_routes_check, int argc, char** argv) {
    show = argc > 1 && std::string(argv[1]) == "--show";
    sharedRoles();
    for (const Named& n : kNamed) {
        for (const bool tools : {false, true})
            for (const bool locked : {false, true}) roles(n, tools, locked);
        critique(n);
        region(n);
    }
    if (failures) return 1;
    std::printf("withheld_names_routes_check: OK\n");
    return 0;
}
