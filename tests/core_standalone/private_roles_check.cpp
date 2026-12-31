// MG-4338, route 7: the roles of a session. The provider is a stand-in behind the shared gate; it only keeps what it gets. A session over
// a song with a private mark sends nothing, with and without tools; a mark set while a role works stops its next request.
// Cases: r7_roles_text r7_role_tools.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/state.h"
#include "private_canary.h"

using namespace mg;
using namespace mg::orch;
namespace pc = private_canary;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

// Keeps every byte it gets. The first answer asks for a tool when tools are offered; `after` runs after each request.
class Receiver : public ai::ModelProvider {
public:
    int calls = 0;
    bool useTools = false;
    std::string text;
    std::function<void(int)> after;
    std::string name() const override { return "receiver-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::localCompatibleCapabilities(false);
        c.toolUse = useTools;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++calls;
        text += r.system;
        for (const auto& t : r.turns) {
            text += "\n" + t.text;
            for (const auto& x : t.toolResults) text += "\n" + x.content;
        }
        ai::StructuredResponse out;
        out.ok = true;
        out.isMock = true;
        out.model = r.model;
        out.stopReason = ai::StopReason::EndTurn;
        out.text = "{}";
        if (useTools && !r.tools.empty() && r.turns.size() == 1) {
            out.stopReason = ai::StopReason::ToolUse;
            out.toolCalls.push_back({"c1", "song_summary", Json::object()});
        }
        if (after) after(calls);
        return out;
    }
};

int session(bool tools) {
    for (const std::string state : {"open", "parts", "whole", "unreadable", "unchecked copy", "marked while it works"}) {
        Receiver receiver;
        receiver.useTools = tools;
        ai::PrivateGateProvider gate(receiver);
        Composition song = state == "parts" ? pc::withParts() : state == "whole" ? pc::whole() : state == "unreadable" ? pc::unreadable() : pc::song();
        mgl::Project project;
        project.score = song;
        auto st = CompositionState::create(project);
        CHECK(st.state);
        SessionConfig cfg;
        cfg.roles = {"harmony_specialist", "melody_specialist", "independent_critic", "reviewer"};
        cfg.provider = &gate;
        cfg.model = "mock-model";
        PrivateMarks present = privateMarksOf(song);
        if (state == "unchecked copy") present = PrivateMarks{PrivateState::Unreadable, {}, true};  // the song itself has no mark
        cfg.privateMarks = [&present] { return present; };
        if (tools) cfg.tools = std::make_shared<RoleToolPolicy>();
        if (state == "marked while it works") receiver.after = [&](int) { present = privateMarksOf(pc::withParts()); };
        CHECK(!validateSessionConfig(cfg));
        Coordinator coordinator(*st.state, cfg);
        coordinator.run();
        std::string log;
        for (const auto& e : coordinator.log().entries()) log += e.message + "\n";
        if (state == "open") {
            CHECK(receiver.calls > (tools ? 1 : 0));
        } else if (state == "marked while it works") {
            CHECK(receiver.calls == 1);  // what had left before the mark
            CHECK(log.find("private") != std::string::npos);
        } else {
            if (receiver.calls) std::fprintf(stderr, "%s: %d requests\n", state.c_str(), receiver.calls);
            CHECK(receiver.calls == 0);
            CHECK(pc::foundIn(receiver.text).empty());
            CHECK(log.find("private") != std::string::npos);
        }
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_roles_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which != "r7_roles_text" && which != "r7_role_tools") {
        std::fprintf(stderr, "unknown case\n");
        return 2;
    }
    if (session(which == "r7_role_tools")) return 1;
    std::printf("private_roles_check %s: OK\n", which.c_str());
    return 0;
}
