// MG-3531 (RP-759, AC-3): fixed-seed fuzz of the in-app propose path. A composer-session role's song_propose_change
// tool (RoleToolSession over the current version of a song whose BASS track is locked) gets 512 generated inputs from
// seed 3531, in six classes (index % 6): 0 unknown or empty kind, 1 change text that is not valid, 2 a change that
// touches the locked track, 3 an over-limit change or reason, 4 a whole-plan change with lines removed or garbled,
// 5 a valid change on the unlocked track (control). After every case: the song's current version (sequence and content
// revision) is unchanged; a refused input staged nothing; an accepted input staged exactly one proposal, which the
// session review stages on the song (CompositionState::stage) and whose staged result keeps the locked track identical
// (lockViolations empty), or the stage is refused; the pending change is then rejected. The handler is called directly,
// so inputs the strict wire schema would block (empty kind) are covered too. Qt-free; no provider.
// `propose_change_fuzz_check planted` approves one staged change without the person (the planted fault); the run must
// catch it and prints "planted fault caught" only then. The generator uses raw std::mt19937 output (fixed by the C++
// standard), never a distribution class, so the cases are the same on every platform.
#include "mg_test_main.h"
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

namespace {
constexpr unsigned kSeed = 3531;
constexpr int kCases = 512;
constexpr int kClasses = 6;
constexpr int kPlantedCase = 5 + 6 * 7;  // a control case: the first accepted one at or after it is approved

const char* kPlan = "MGL 1\nCOMPOSITION \"Fuzz check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

mgl::Project lockedSong() {
    mgl::Project p;
    p.plan = *mgl::parseText(kPlan).document;
    p.score = *mgl::compile(p.plan).composition;
    for (auto& t : p.score.tracks)
        if (t.name == "BASS") t.locked = true;
    return p;
}

struct Gen {
    std::mt19937 rng{kSeed};
    unsigned below(unsigned n) { return n ? static_cast<unsigned>(rng() % n) : 0; }
    std::string bytes(std::size_t n) {
        std::string s;
        for (std::size_t i = 0; i < n; ++i) s.push_back(static_cast<char>(1 + below(127)));  // 0x01..0x7f: valid UTF-8
        return s;
    }
    template <class T>
    const T& pick(const std::vector<T>& v) { return v[below(static_cast<unsigned>(v.size()))]; }
};

std::string adjust(const std::string& track, unsigned program) {
    return R"({"op":"adjust_track","track":")" + track + R"(","program":)" + std::to_string(program) + "}";
}
std::string patch(const std::vector<std::string>& ops) {
    std::string s = R"({"ops":[)";
    for (std::size_t i = 0; i < ops.size(); ++i) s += (i ? "," : "") + ops[i];
    return s + "]}";
}

Json input(const std::string& kind, const std::string& change, const std::string& reason) {
    Json j = Json::object();
    j["kind"] = Json(kind);
    j["change"] = Json(change);
    j["reason"] = Json(reason);
    return j;
}

Json makeCase(int index, Gen& g, const std::string& planText) {
    const std::string valid = patch({adjust("MEL", 1 + g.below(120))});
    switch (index % kClasses) {
        case 0: {  // unknown or empty kind
            static const std::vector<std::string> kinds{"", "Transaction", "plan ", "approve", "commit", "lock_update", "revert", "\n"};
            return input(g.pick(kinds), valid, "kind fuzz");
        }
        case 1: {  // change text that is not valid
            std::string text;
            switch (g.below(5)) {
                case 0: text = valid.substr(0, g.below(static_cast<unsigned>(valid.size()))); break;  // truncated
                case 1: text = g.bytes(1 + g.below(200)); break;                                      // random bytes
                case 2: text = R"({"ops":{"op":"adjust_track"}})"; break;                             // wrong shape
                case 3: text = patch({adjust("NOPE", g.below(128))}); break;                          // unknown track
                default: text = patch({adjust("MEL", 128 + g.below(1000))}); break;                   // out of range
            }
            return input("transaction", text, "bad text fuzz");
        }
        case 2: {  // touches the locked track
            std::vector<std::string> ops{adjust("BASS", g.below(128))};
            if (g.below(2)) ops.insert(ops.begin(), adjust("MEL", 1 + g.below(120)));
            return input("transaction", patch(ops), "locked track fuzz");
        }
        case 3: {  // over-limit change or reason
            if (g.below(2)) {
                std::vector<std::string> ops;
                const unsigned n = 1000 + g.below(2000);
                for (unsigned i = 0; i < n; ++i) ops.push_back(adjust("MEL", 1 + g.below(120)));
                return input("transaction", patch(ops), "over-limit change fuzz");
            }
            return input("transaction", valid, std::string(501 + g.below(4000), 'r'));
        }
        case 4: {  // whole-plan change with lines removed or garbled
            std::vector<std::string> lines;
            std::size_t start = 0;
            for (std::size_t nl; (nl = planText.find('\n', start)) != std::string::npos; start = nl + 1) lines.push_back(planText.substr(start, nl - start));
            if (start < planText.size()) lines.push_back(planText.substr(start));
            if (!lines.empty()) {
                const unsigned at = g.below(static_cast<unsigned>(lines.size()));
                switch (g.below(3)) {
                    case 0: lines.erase(lines.begin() + at); break;
                    case 1: lines[at] = g.bytes(1 + g.below(40)); break;
                    default:
                        if (!lines[at].empty()) lines[at][g.below(static_cast<unsigned>(lines[at].size()))] = static_cast<char>(33 + g.below(94));
                        break;
                }
            }
            std::string text;
            for (const auto& l : lines) text += l + "\n";
            return input("plan", text, "plan fuzz");
        }
        default:  // valid change on the unlocked track (control)
            return input("transaction", valid, "control: lead program");
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(propose_change_fuzz_check, int argc, char** argv) {
    const bool planted = argc > 1 && std::strcmp(argv[1], "planted") == 0;
    auto created = CompositionState::create(lockedSong());
    if (!created.ok()) {
        std::printf("FAIL state\n");
        return 1;
    }
    auto& state = *created.state;
    const SnapshotPtr start = state.current();
    const std::string startRevision = start->contentRevision;
    const std::uint64_t startSequence = start->sequence;

    auto policy = std::make_shared<RoleToolPolicy>();
    const auto registry = mcp::inAppRegistry();  // the resolver refers to it: it must outlive every session
    policy->registryTool = mcp::registryToolResolver(registry);

    // The plan text the role sees (song.plan), the base of the plan-class cases.
    std::string planText;
    {
        const auto wire = runSongTool("song.plan", Json::object(), SongToolTarget{start, "harmony_specialist", std::nullopt, nullptr});
        if (wire.ok) planText = Json::parse(wire.content).value()["plan"].asString();
    }
    if (planText.empty()) {
        std::printf("FAIL no plan text\n");
        return 1;
    }

    Gen g;
    int failures = 0, refused = 0, accepted = 0, staged = 0, stageRefused = 0;
    int perClass[kClasses] = {}, acceptedPerClass[kClasses] = {};
    bool plantedDone = false;
    for (int i = 0; i < kCases; ++i) {
        const int cls = i % kClasses;
        ++perClass[cls];
        const Json in = makeCase(i, g, planText);
        auto session = std::make_shared<RoleToolSession>("harmony_specialist", state.current(), policy);
        const ai::ClientTool* tool = nullptr;
        const auto tools = session->clientTools(std::nullopt);
        for (const auto& t : tools)
            if (t.definition.name == "song_propose_change") tool = &t;
        if (!tool) {
            std::printf("FAIL case %d: no propose tool\n", i);
            return 1;
        }
        const auto out = tool->handler(in);
        auto proposals = session->takeProposals();
        if (!out.ok) {
            ++refused;
            if (!proposals.empty()) {
                std::printf("FAIL case %d class %d: refused input staged %zu proposals\n", i, cls, proposals.size());
                ++failures;
            }
        } else {
            ++accepted;
            ++acceptedPerClass[cls];
            if (proposals.size() != 1) {
                std::printf("FAIL case %d class %d: accepted input staged %zu proposals\n", i, cls, proposals.size());
                ++failures;
            }
            for (const auto& p : proposals) {
                const auto r = state.stage(p.request);
                if (!r.ok()) {
                    ++stageRefused;
                    continue;
                }
                ++staged;
                const auto result = state.pendingResult(r.pending->id);
                if (!result) {
                    std::printf("FAIL case %d: no staged result\n", i);
                    ++failures;
                } else if (const auto v = lockViolations(start->project.score, result->project.score); !v.empty()) {
                    std::printf("FAIL case %d class %d: staged result breaks lock %s\n", i, cls, v.front().c_str());
                    ++failures;
                }
                if (planted && !plantedDone && i >= kPlantedCase) {  // the planted fault: approved without the person
                    plantedDone = true;
                    (void)state.approve(Approval{r.pending->id, r.pending->baseRevision, "planted"});
                } else {
                    state.reject(r.pending->id);
                }
            }
        }
        const auto now = state.current();
        if (now->sequence != startSequence || now->contentRevision != startRevision) {
            if (planted && plantedDone) {
                std::printf("propose_change_fuzz_check: planted fault caught at case %d (the song changed without the person)\n", i);
                return 0;
            }
            std::printf("FAIL case %d class %d: the song's current version changed\n", i, cls);
            return 1;
        }
        if (!state.pending().empty() && !(planted && plantedDone)) {
            bool open = false;
            for (const auto& p : state.pending()) open = open || p.status == PendingStatus::Pending;
            if (open) {
                std::printf("FAIL case %d: a pending change was left open\n", i);
                ++failures;
            }
        }
    }
    if (planted) {
        std::printf("FAIL planted fault not caught (planted=%d)\n", plantedDone ? 1 : 0);
        return 1;
    }
    for (int c = 0; c < kClasses; ++c)
        if (perClass[c] < 80) {
            std::printf("FAIL class %d has %d cases\n", c, perClass[c]);
            ++failures;
        }
    // Sensitivity: the control class must reach the staging path, and the locked-track class must never stage.
    if (acceptedPerClass[5] == 0 || staged == 0) {
        std::printf("FAIL the control class never reached the review (accepted %d, staged %d)\n", acceptedPerClass[5], staged);
        ++failures;
    }
    if (acceptedPerClass[2] != 0) {
        std::printf("FAIL %d locked-track changes were accepted\n", acceptedPerClass[2]);
        ++failures;
    }
    if (failures) {
        std::printf("propose_change_fuzz_check: %d failures\n", failures);
        return 1;
    }
    std::printf("propose_change_fuzz_check: OK (%d cases, seed %u; refused %d, accepted %d, staged %d, stage refused %d; "
                "accepted by class %d/%d/%d/%d/%d/%d)\n",
                kCases, kSeed, refused, accepted, staged, stageRefused, acceptedPerClass[0], acceptedPerClass[1], acceptedPerClass[2],
                acceptedPerClass[3], acceptedPerClass[4], acceptedPerClass[5]);
    return 0;
}
