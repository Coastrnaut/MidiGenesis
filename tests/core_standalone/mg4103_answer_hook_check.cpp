// MG-4103 T004: the coordinator hands each tools-off answer's proposals to the caller before the next request is sent.
//   good, good, failure: the proposals of the answers before the failure were handed over before the next request
//   a reason from the caller ends the run as failed (orch.coord.keep) and nothing more is sent
// The model is a scripted stand-in (a mock, not a real model). Qt-free, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/state.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

// The song of the studio test (tests/gui/test_mg4103_composer_keeps_each.cpp): several roles bring proposals on it.
const char* kSong =
    "MGL 1\nCOMPOSITION \"Answer hook\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; REGISTER C3..G4 }\n";

std::unique_ptr<CompositionState> makeState() {
    auto parsed = mgl::parseText(kSong);
    if (!parsed.document) return nullptr;
    mgl::Project p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (!compiled.composition) return nullptr;
    p.score = *compiled.composition;
    return std::move(CompositionState::create(std::move(p)).state);
}

// MOCK: answers every request; with failAt, that request (1-based) fails as an overloaded provider.
class Scripted : public ai::ModelProvider {
public:
    int failAt = 0;
    std::vector<std::string>* events = nullptr;
    int sent = 0;
    std::string name() const override { return "answer-hook-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++sent;
        if (events) events->push_back("send " + std::to_string(sent) + (req.role.empty() ? std::string() : " " + req.role));
        ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        r.usage.reported = true;
        r.usage.inputTokens = 100;
        r.usage.outputTokens = 10;
        if (sent == failAt) {
            r.ok = false;
            r.failure = ai::makeFailure(ai::FailureKind::Overloaded, "mock.overloaded", "the scripted provider is overloaded");
            return r;
        }
        r.ok = true;
        r.text = R"({"commentary":"Scripted answer."})";  // as the studio test: each role falls back to its own proposals
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
};

struct Run {
    SessionStatus status = SessionStatus::Idle;
    std::string error;
    int sent = 0;
    std::vector<std::string> events;  // "send N" and "keep <role> <ids>" in the order they happened
    std::set<std::string> handed;     // proposal ids handed to the caller
    std::set<std::string> collected;  // proposal ids the run collected (every proposal of the session)
    std::size_t waiting = 0;          // staged at the end
};

Run session(int failAt, int refuseAtHook, bool planted) {
    Run out;
    auto st = makeState();
    if (!st) return out;
    Scripted model;
    model.failAt = failAt;
    model.events = &out.events;
    SessionConfig cfg;
    cfg.provider = &model;
    // Every coordinator role that can bring proposals on this song, each with its own request (the default session plus
    // the opt-in specialists and the generation specialists form, melody and bass, whose answers bring proposals on this
    // song), so the run has answers with proposals before a failing request.
    cfg.roles = defaultSessionRoles();
    for (const char* r : {"harmony_specialist", "percussion_specialist", "counterpoint_specialist", "expression_specialist", "genre_specialist",
                          "form_specialist", "melody_specialist", "bass_specialist"})
        cfg.roles.emplace_back(r);
    cfg.budget.maxSteps = 32;
    cfg.budget.providerCallsPerSession = 32;
    cfg.budget.proposalsPerSession = 32;
    int hooks = 0;
    if (!planted)
        cfg.keepAnswer = [&](const std::string& role, const Snapshot& base, const std::vector<SessionProposal>& answer) -> std::optional<std::string> {
            std::string ids;
            for (const auto& p : answer) {
                ids += " " + p.id;
                out.handed.insert(p.id);
            }
            out.events.push_back("keep " + role + ids + " at sequence " + std::to_string(base.sequence));
            if (++hooks == refuseAtHook) return std::string("the scripted store refuses the answer");
            return std::nullopt;
        };
    Coordinator c(*st, cfg);
    out.status = c.run();
    out.error = c.error();
    out.sent = model.sent;
    for (const auto& p : c.proposals()) out.collected.insert(p.id);
    out.waiting = st->pending().size();
    return out;
}

void print(const char* what, const Run& r) {
    std::printf("%s: %s, %d request(s), %zu handed, %zu collected, %zu waiting%s%s\n", what, sessionStatusName(r.status).c_str(), r.sent,
                r.handed.size(), r.collected.size(), r.waiting, r.error.empty() ? "" : "; ", r.error.c_str());
    for (const auto& e : r.events) std::printf("  %s\n", e.c_str());
}

// Every proposal the run collected was handed over before the end.
std::string judgeHanded(const Run& r) {
    if (r.collected.empty()) return "the run collected no proposal";
    for (const auto& id : r.collected)
        if (!r.handed.count(id)) return "proposal " + id + " was not handed over";
    return {};
}
}  // namespace

MG_TEST_MAIN(mg4103_answer_hook_check) {
    // 0. Which answers bring proposals on this song: a run without failure; each "keep" follows the request whose answer
    // it holds (every role sends its own request).
    const Run probe = session(0, 0, false);
    print("probe", probe);
    std::vector<int> withProposals;  // 1-based requests whose answer brought proposals
    {
        int lastSend = 0;
        for (const auto& e : probe.events) {
            if (e.rfind("send ", 0) == 0) lastSend = std::stoi(e.substr(5));
            else if (e.rfind("keep ", 0) == 0 && lastSend > 0 && (withProposals.empty() || withProposals.back() != lastSend))
                withProposals.push_back(lastSend);
        }
    }
    CHECK(withProposals.size() >= 2);  // the song really brings two answers with proposals

    // 1. good, good, failure: the request after the second answer with proposals fails; both answers' proposals were
    // handed over before that request was sent.
    const int failAt = withProposals[1] + 1;
    const Run g = session(failAt, 0, false);
    print("good, good, failure", g);
    CHECK(judgeHanded(g).empty());
    const std::string failing = "send " + std::to_string(failAt);
    std::size_t failIndex = g.events.size(), keepsBefore = 0;
    for (std::size_t i = 0; i < g.events.size(); ++i) {
        if (g.events[i] == failing || g.events[i].rfind(failing + " ", 0) == 0) {  // "send N" or "send N <role>"
            failIndex = i;
            break;
        }
        if (g.events[i].rfind("keep ", 0) == 0) ++keepsBefore;
    }
    CHECK(failIndex < g.events.size() && keepsBefore >= 2);  // stored before the failing request was sent

    // 2. The caller cannot store the first answer: the run ends failed and nothing more is sent, but that paid answer is
    // not lost: the review before the end lists every proposal handed over, and they wait for the person's approval
    // (reader K 1: before this, the run ended without a review and the answer was listed nowhere).
    const Run refused = session(0, 1, false);
    print("refused", refused);
    CHECK(refused.status == SessionStatus::Failed);
    CHECK(refused.error.find("orch.coord.keep") != std::string::npos);
    int sendsBeforeKeep = 0;
    for (const auto& e : refused.events) {
        if (e.rfind("keep ", 0) == 0) break;
        ++sendsBeforeKeep;
    }
    CHECK(refused.sent == sendsBeforeKeep);
    CHECK(!refused.handed.empty());
    for (const auto& id : refused.handed) CHECK(refused.collected.count(id) == 1);  // listed by the review
    CHECK(refused.waiting >= 1);  // staged, waiting for approval

    // 3. Planted record: a run without the hook hands nothing over; the judge must name it.
    const Run none = session(0, 0, true);
    CHECK(!judgeHanded(none).empty());
    std::printf("mg4103_answer_hook_check: OK (planted record rejected: %s)\n", judgeHanded(none).c_str());
    return 0;
}
