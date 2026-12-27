// MG-4340: an AI, a role or an assistant changes no private part, whichever way its answer comes in; the person still may.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"
#include "private_canary.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
namespace pc = private_canary;

int answers() {
    Composition song = pc::song();
    // Private: the canary track, and bars 9 to 12 of the lead.
    CHECK(setPrivateMarks(song, {pc::trackMark(song, 2, "pm1"), pc::barsMark(song, 9, 12, {song.tracks[0].id}, "pm2")}).ok());
    const auto inBars = [](const Composition& c, const Note& n) { return n.start >= pc::bar(c, 9) && n.start < pc::bar(c, 13); };
    struct Change {
        const char* name;
        std::function<void(Composition&)> make;
        const char* code;  // for an AI; a person's own edit always goes in
    };
    const std::vector<Change> changes{
        {"a note of the private track", [](Composition& c) { c.tracks[2].notes[5].pitch += 1; }, "private.part"},
        {"a note more on it", [](Composition& c) { c.tracks[2].notes.push_back(pc::note(c, 0, 120, 90)); }, "private.part"},
        {"its notes taken away", [](Composition& c) { c.tracks[2].notes.clear(); }, "private.part"},
        {"its instrument", [](Composition& c) { c.tracks[2].program = (c.tracks[2].program + 5) % 128; }, "private.part"},
        {"a note in the private bars",
         [&](Composition& c) {
             for (auto& n : c.tracks[0].notes)
                 if (inBars(c, n)) {
                     n.velocity = 30;
                     break;
                 }
         },
         "private.part"},
        {"a note more in the private bars", [](Composition& c) { c.tracks[0].notes.push_back(pc::note(c, pc::bar(c, 10), 120, 90)); }, "private.part"},
        {"a note beside them", [](Composition& c) { c.tracks[0].notes[0].pitch += 2; }, ""},
        {"the bass", [](Composition& c) { c.tracks[1].notes[3].velocity = 60; }, ""},
    };
    for (const auto& change : changes) {
        for (const bool draft : {true, false}) {  // a role's own draft; an answer that the person takes over
            MemoryWorkspaceStore store;
            auto s = WorkspaceService::create(store, "Yard");
            CHECK(s.ok());
            const auto commit = [&](const std::string& branch, const Composition& c, ChangeKind kind, const Actor& who) {
                ChangeRequest r;
                r.branch = branch;
                auto head = s->snapshot(branch);
                r.baseToken = head->token.str();
                r.proposed = envelopeFromScore(c).value();
                r.kind = kind;
                r.reason = "test";
                auto done = s->commit(r, who);
                return done.ok() ? std::string() : done.error().code;
            };
            CHECK(commit("main", song, ChangeKind::ManualEdit, Actor::user()).empty());
            CHECK(s->createBranch("Draft", BranchKind::Draft, "main", Actor::user()).ok());
            auto head = s->snapshot("main");
            Composition next = head->envelope.score;
            change.make(next);
            const std::string branch = draft ? "Draft" : "main";
            const auto got = draft ? commit(branch, next, ChangeKind::AgentPatch, Actor::agent("arranger")) : commit(branch, next, ChangeKind::Approval, Actor::user());
            if (got != change.code) {
                std::fprintf(stderr, "%s (%s): '%s' instead of '%s'\n", change.name, draft ? "role" : "taken over", got.c_str(), change.code);
                return 1;
            }
            if (!got.empty()) CHECK(commit(branch, next, ChangeKind::ManualEdit, Actor::user()).empty());  // the person may
            auto after = s->snapshot(branch);
            CHECK(hasPrivateMarks(after->envelope.score));
        }
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(private_answer_check, int argc, char** argv) {
    const int rc = argc > 1 && std::string(argv[1]) == "answers" ? answers() : 2;
    if (rc == 0) std::puts("private_answer_check answers: OK");
    return rc;
}
