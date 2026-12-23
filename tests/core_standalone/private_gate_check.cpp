// MG-4338: the rule that keeps a song with private marks away from every AI, and the layer that applies it. Qt-free; the receiver is
// a stand-in that only counts. Cases: rule.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/structured.h"
#include "private_canary.h"

using namespace mg;
using namespace mg::ai;
namespace pc = private_canary;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

std::string codeOf(const SongContent& c) {
    auto e = privateRefusal(c);
    return e ? e->code : std::string("sent");
}
PrivateMarksSource now(const Composition& c) {
    return [m = privateMarksOf(c)] { return m; };
}
StructuredRequest request(SongContent content) {
    StructuredRequest r;
    r.model = "m";
    r.turns = {{"user", "text", {}, {}}};
    r.maxTokens = 64;
    r.content = std::move(content);
    return r;
}

int rule() {
    const Composition plain = pc::song();
    // The decision, case by case.
    CHECK(codeOf(SongContent()) == "private.no_statement");
    CHECK(codeOf(SongContent::noSong()) == "sent");
    CHECK(codeOf(SongContent::of(plain, now(plain))) == "sent");
    CHECK(codeOf(SongContent::askedIn(now(plain))) == "sent");
    CHECK(codeOf(SongContent::of(plain, {})) == "private.unreadable");  // nobody can say what is marked now
    CHECK(codeOf(SongContent::askedIn({})) == "private.unreadable");
    CHECK(codeOf(SongContent::of(plain, now(pc::withParts()))) == "private.part");
    CHECK(codeOf(SongContent::of(pc::withParts(), now(plain))) == "private.part");  // the text's own version counts too
    CHECK(codeOf(SongContent::of(plain, now(pc::whole()))) == "private.whole_song");
    CHECK(codeOf(SongContent::of(plain, now(pc::unreadable()))) == "private.unreadable");
    CHECK(codeOf(SongContent::of(pc::unreadable(), now(plain))) == "private.unreadable");
    CHECK(codeOf(SongContent::askedIn(now(pc::withParts()))) == "private.part");
    // A text that was written from such a song.
    CHECK(codeOf(SongContent::ofText("MGL 1\ntitle \"Yard\"")) == "sent");
    CHECK(codeOf(SongContent::ofText(withPrivateLine("MGL 1\ntitle \"Yard\""))) == "private.whole_song");
    CHECK(codeOf(SongContent::ofText("MGL 1\n   " + std::string(kPrivateTextLine))) == "private.whole_song");
    // Words that a person gives: a pasted text of such a song is found in the instructions, in a later turn and in what a tool answered.
    const std::string pasted = "make it like this:\n" + withPrivateLine("MGL 1\ntitle \"Yard\"");
    CHECK(!privateTextRefusal({}) && !privateTextRefusal({"a calm song", "my private diary set to music"}));
    CHECK(privateTextRefusal({"a calm song", pasted}) && privateTextRefusal({pasted})->code == "private.text");
    {
        StructuredResponse yes{true, "ok"};
        ScriptedModelProvider one("receiver", localCompatibleCapabilities(false), {yes});
        PrivateGateProvider layer(one);
        auto system = request(SongContent::noSong()), turn = system, tool = system;
        system.system = pasted;
        turn.turns.push_back({"assistant", "ok", {}, {}});
        turn.turns.push_back({"user", pasted, {}, {}});
        tool.turns.push_back({"assistant", "", {}, {}});
        tool.turns.push_back({"user", "", {}, {ToolResult{"t1", pasted}}});
        for (const auto& r : {system, turn, tool}) {
            const auto no = layer.send(r);
            CHECK(!no.ok && no.failure.code == "private.text" && failedBeforeSending(no.failure) && one.calls() == 0);
        }
        CHECK(layer.send(request(SongContent::noSong())).ok && one.calls() == 1);
    }
    // The sentences name what the person can do, and nothing of the marked music.
    for (const auto& c : {pc::withParts(), pc::whole(), pc::unreadable()}) {
        const auto e = privateRefusal(privateMarksOf(c));
        CHECK(e && e->message.rfind("Not sent: ", 0) == 0 && e->message.find("private") != std::string::npos);
        CHECK(pc::foundIn(e->message).empty() && isPrivateRefusal(e->code));
    }
    // The layer: the receiver gets the request only when the rule says so, and the marks are read at that moment.
    StructuredResponse ok{true, "ok"};
    ScriptedModelProvider receiver("receiver", localCompatibleCapabilities(false), {ok, ok, ok});
    PrivateGateProvider gate(receiver);
    Composition present = plain;
    const auto live = SongContent::of(plain, [&present] { return privateMarksOf(present); });
    CHECK(gate.send(request(live)).ok && receiver.calls() == 1);
    present = pc::withParts();
    const auto refused = gate.send(request(live));
    CHECK(!refused.ok && refused.failure.code == "private.part" && receiver.calls() == 1);
    CHECK(refused.failure.kind == FailureKind::PolicyRefused && failedBeforeSending(refused.failure));
    present = plain;
    CHECK(gate.send(request(live)).ok && receiver.calls() == 2);
    CHECK(gate.send(request(SongContent())).failure.code == "private.no_statement" && receiver.calls() == 2);
    // The song's own layer says "this song" for whatever passes through it.
    present = pc::whole();
    SongScopedProvider scoped(gate, plain, [&present] { return privateMarksOf(present); });
    CHECK(scoped.send(request(SongContent::noSong())).failure.code == "private.whole_song" && receiver.calls() == 2);
    // A refusal is no failure of the provider: nothing else is asked and no offline plan takes its place.
    StructuredOptions options;
    options.content = live;
    FallbackReport report;
    const auto plan = planWithStructuredFallback(&gate, "a calm song", 1, &report, options);
    CHECK(!plan.ok() && plan.error().code == "private.whole_song" && report.retries.sent == 0 && receiver.calls() == 2);
    std::puts("private_gate_check rule: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_gate_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "rule") return rule();
    std::fprintf(stderr, "unknown case\n");
    return 2;
}
