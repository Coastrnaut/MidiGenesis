// MG-2975: the coordinator (MG-218) holds its windows, refusals and limits.
//   windows  backlog.mg_2975.ac01_proposal_windows: each generation specialist proposes in its own (track, section) window
//   invalid  backlog.mg_2975.ac02_invalid_proposals: stale, failed and no-effect proposals are invalid, each with its reason
//   limits   backlog.mg_2975.ac03_limits_and_stop: calls per role, output tokens per session, a stop from a second thread
// Each mode has a judge that names the first broken rule; it reads the real session and then planted records, which it must
// reject. The model is a scripted stand-in (a mock, not a real model). Qt-free, no network.
#include "mg_test_main.h"
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

const char* kSong =
    "MGL 1\nCOMPOSITION \"Limits check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
    "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
    "SECTION OUTRO 8 BARS { TYPE OUTRO; ENERGY 0.3 }\nHARMONY main { Am | F | C | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER A3..E5 }\n"
    "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO }\n";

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

bool contains(const std::string& text, const std::string& word) { return text.find(word) != std::string::npos; }

// Prints a planted record that the judge let through.
bool rejects(const std::string& verdict, const char* planted) {
    if (verdict.empty()) std::fprintf(stderr, "planted fault not found: %s\n", planted);
    return !verdict.empty();
}

// ---------------- windows ----------------
struct WindowUse {
    std::string role, track, section;
    int fromBar = 0, toBar = 0;
    bool proposalStage = false;
    std::set<std::pair<std::string, int>> touched;  // (track, bar)
    bool other = false;                             // a change to another track, the chords or the plan
    std::map<int, std::string> before, after;       // bar -> engine that wrote it, for the window's track
};

std::string judgeWindows(const std::vector<WindowUse>& uses) {
    std::set<std::string> roles, windows;
    for (const auto& u : uses) {
        if (!u.proposalStage) return u.role + " does not run in the proposal stage";
        if (!roles.insert(u.role).second) return u.role + " has a second window";
        if (u.track.empty()) return u.role + " has no window";
        if (!windows.insert(u.track + "/" + u.section).second) return u.role + " shares its window";
        if (u.touched.empty()) return u.role + " proposed nothing";
        if (u.other) return u.role + " changes more than notes";
        for (const auto& [track, bar] : u.touched)
            if (track != u.track || bar < u.fromBar || bar > u.toBar) return u.role + " touches " + track + " bar " + std::to_string(bar);
        // the track may name a new engine; the bars outside the window still say which engine wrote them
        if (u.before.empty()) return u.role + ": the engines of its track are unknown";
        for (const auto& [bar, engine] : u.before)
            if ((bar < u.fromBar || bar > u.toBar) && (!u.after.count(bar) || u.after.at(bar) != engine)) return u.role + " changes the engine of bar " + std::to_string(bar);
    }
    for (const auto& r : specialistRoles())
        if (!roles.count(r)) return r + " did not run";
    return {};
}

std::map<int, std::string> enginesOf(const mgl::Project& p, const std::string& track) {
    std::map<int, std::string> out;
    for (const auto& t : p.score.tracks) {
        if (t.name != track) continue;
        const auto bars = mgl::engineBars(p.plan, p.score, t);
        if (!bars) continue;
        for (const auto& e : *bars)
            for (int bar = e.from; bar <= e.to; ++bar) out[bar] = e.engine;
    }
    return out;
}

int windows() {
    auto st = makeState();
    CHECK(st);
    const auto snap = st->current();
    SessionConfig cfg;
    cfg.roles = specialistRoles();
    Coordinator c(*st, cfg);
    CHECK(c.run() == SessionStatus::Completed);
    std::vector<WindowUse> uses;
    for (const auto& a : assignSpecialists(*snap)) {
        WindowUse u{a.role, a.track, a.section, a.fromBar, a.toBar, false, {}, false, enginesOf(snap->project, a.track), {}};
        u.after = u.before;
        for (const auto& e : c.log().entries())
            if (e.role == a.role && e.event == "start") u.proposalStage = e.stage == "proposal";
        for (const auto& p : c.proposals()) {
            if (p.role != a.role) continue;
            u.touched.insert(p.footprint.cells.begin(), p.footprint.cells.end());
            u.other = u.other || p.footprint.whole || !p.footprint.chordBars.empty();
            for (const auto& t : p.footprint.tracks) u.other = u.other || t != a.track;
            for (const auto& path : p.footprint.planPaths) {
                const auto index = std::find_if(snap->project.plan.tracks.begin(), snap->project.plan.tracks.end(), [&](const auto& t) { return t.name == a.track; }) - snap->project.plan.tracks.begin();
                u.other = u.other || path != "/tracks/" + std::to_string(index) + "/engine";
            }
            auto changed = snap->project;
            CHECK(mgl::applyTransaction(changed, p.request.transaction).ok);
            u.after = enginesOf(changed, a.track);
        }
        std::printf("%s: %s in %s, bars %d-%d, %zu bar(s) touched\n", u.role.c_str(), u.track.c_str(), u.section.c_str(), u.fromBar, u.toBar, u.touched.size());
        uses.push_back(std::move(u));
    }
    const std::string verdict = judgeWindows(uses);
    if (!verdict.empty()) std::fprintf(stderr, "%s\n", verdict.c_str());
    CHECK(verdict.empty());
    CHECK(uses.size() == 5 && st->current()->sequence == snap->sequence);

    auto planted = uses;
    planted[1].touched.insert({planted[1].track, planted[1].toBar + 1});
    CHECK(rejects(judgeWindows(planted), "a bar outside the window"));
    planted = uses;
    planted[2].touched.insert({uses[1].track, uses[2].fromBar});
    CHECK(rejects(judgeWindows(planted), "another track"));
    planted = uses;
    planted.push_back(uses[0]);
    planted.back().section = "ELSEWHERE";
    CHECK(rejects(judgeWindows(planted), "a second window for a role"));
    planted = uses;
    planted[3].track = uses[1].track;
    planted[3].section = uses[1].section;
    CHECK(rejects(judgeWindows(planted), "a shared window"));
    planted = uses;
    planted[4].proposalStage = false;
    CHECK(rejects(judgeWindows(planted), "another stage"));
    planted = uses;
    planted[2].after[planted[2].toBar + 1] = "another_engine";
    CHECK(rejects(judgeWindows(planted), "the engine of a bar outside the window"));
    std::printf("coordinator_limits_check: windows OK, 6 planted faults rejected\n");
    return 0;
}

// ---------------- invalid ----------------
ChangeRequest change(const Snapshot& s, const std::string& track, std::optional<int> velocity, std::optional<bool> mute) {
    auto r = requestOn(s, "transition_specialist", ChangeKind::Transaction);
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::AdjustTrack;
    o.track = track;
    if (velocity) o.velocityOffset = *velocity;
    o.mute = mute;
    r.transaction.ops = {o};
    r.rationale = "limits check";
    return r;
}

struct Refusal {
    const char* word;  // expected in the reason
    MergeDecision decision = MergeDecision::Pending;
    std::string reason;
    bool waiting = false;
};

std::string judgeRefusals(const std::vector<Refusal>& refusals) {
    for (const auto& r : refusals) {
        if (r.decision != MergeDecision::Invalid) return std::string(r.word) + ": decided " + mergeDecisionName(r.decision);
        if (!contains(r.reason, r.word)) return std::string(r.word) + ": the reason says '" + r.reason + "'";
        if (r.waiting) return std::string(r.word) + ": waits for approval";
    }
    return {};
}

int invalid() {
    auto st = makeState();
    CHECK(st);
    const auto old = st->current();
    // the person changes the song, so everything prepared on `old` is stale
    auto mine = change(*old, "PAD", -5, std::nullopt);
    mine.author = "user";
    const auto staged = st->stage(mine);
    CHECK(staged.ok() && st->approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
    const auto now = st->current();
    CHECK(now->sequence == old->sequence + 1);

    SessionConfig cfg;
    cfg.roles = {kReviewerRole};
    Coordinator c(*st, cfg);
    const std::vector<std::pair<std::string, const char*>> sent = {
        {c.submit("transition_specialist", change(*old, "BASS", -4, std::nullopt)), "prepared on sequence"},
        {c.submit("transition_specialist", change(*now, "NO_SUCH_TRACK", -4, std::nullopt)), "NO_SUCH_TRACK"},
        {c.submit("transition_specialist", change(*now, "LEAD", std::nullopt, false)), "no effect"}};
    const std::string good = c.submit("transition_specialist", change(*now, "BASS", -4, std::nullopt));
    CHECK(c.run() == SessionStatus::Completed);
    std::vector<Refusal> refusals;
    bool goodWaits = false;
    for (const auto& p : c.proposals()) {
        const bool waiting = p.status == ProposalStatus::Staged || !p.pendingId.empty();
        if (p.id == good) goodWaits = waiting && p.decision == MergeDecision::Kept;
        for (const auto& [id, word] : sent)
            if (p.id == id) refusals.push_back({word, p.decision, p.reason, waiting});
    }
    for (const auto& r : refusals) std::printf("%s: %s\n", mergeDecisionName(r.decision).c_str(), r.reason.c_str());
    const std::string verdict = judgeRefusals(refusals);
    if (!verdict.empty()) std::fprintf(stderr, "%s\n", verdict.c_str());
    CHECK(refusals.size() == 3 && verdict.empty() && goodWaits);
    CHECK(contains(refusals[0].reason, std::to_string(old->sequence)) && contains(refusals[0].reason, std::to_string(now->sequence)));
    std::size_t waiting = 0;
    for (const auto& p : st->pending()) waiting += p.status == PendingStatus::Pending;
    CHECK(waiting == 1 && st->current()->sequence == now->sequence);

    auto planted = refusals;
    planted[0].decision = MergeDecision::Kept;
    CHECK(rejects(judgeRefusals(planted), "a stale proposal kept"));
    planted = refusals;
    planted[1].reason = "invalid";
    CHECK(rejects(judgeRefusals(planted), "no reason given"));
    planted = refusals;
    planted[2].waiting = true;
    CHECK(rejects(judgeRefusals(planted), "a proposal without effect waits"));
    std::printf("coordinator_limits_check: invalid OK, 3 planted faults rejected\n");
    return 0;
}

// ---------------- limits ----------------
// Answers every request at once with `tokensPerAnswer` output tokens. With `holdFirst` a call signals that it began and
// waits until release().
class StandIn : public ai::ModelProvider {
public:
    int tokensPerAnswer = 10;
    bool hold = false;
    std::vector<int> asked;  // output tokens each request may use
    std::string name() const override { return "limits-check-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::unique_lock<std::mutex> lock(mutex_);
        asked.push_back(req.maxTokens);
        began_ = true;
        changed_.notify_all();
        if (hold) changed_.wait(lock, [this] { return released_; });
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.text = R"({"commentary":"Scripted answer.","form":[],"narrative":[]})";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.inputTokens = 100;
        r.usage.outputTokens = std::min(tokensPerAnswer, req.maxTokens);
        return r;
    }
    void waitUntilCalled() {
        std::unique_lock<std::mutex> lock(mutex_);
        changed_.wait(lock, [this] { return began_; });
    }
    void release() {
        std::lock_guard<std::mutex> lock(mutex_);
        released_ = true;
        changed_.notify_all();
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    bool began_ = false, released_ = false;
};

struct Spent {
    int callLimit = 0;
    std::int64_t tokenLimit = 0;
    std::map<std::string, int> calls;  // per role
    std::vector<int> asked;            // output tokens per request, in order
    int tokensPerAnswer = 0;
    bool offlineLogged = false;
};

std::string judgeSpent(const Spent& s) {
    for (const auto& [role, n] : s.calls)
        if (n > s.callLimit) return role + " made " + std::to_string(n) + " calls";
    std::int64_t left = s.tokenLimit;
    for (int asked : s.asked) {
        if (left <= 0) return "a call was made with no tokens left";
        if (asked > left) return "a request asks for " + std::to_string(asked) + " of " + std::to_string(left) + " tokens";
        left -= std::min(s.tokensPerAnswer, asked);
    }
    if (left <= 0 && !s.offlineLogged) return "the change to offline work is not in the log";
    return {};
}

Spent session(int callsPerRole, std::int64_t tokens, int tokensPerAnswer) {
    auto st = makeState();
    StandIn model;
    model.tokensPerAnswer = tokensPerAnswer;
    SessionConfig cfg;
    cfg.provider = &model;
    cfg.budget.providerCallsPerRole = callsPerRole;
    cfg.budget.providerCallsPerSession = 32;
    cfg.budget.outputTokensPerSession = tokens;
    Coordinator c(*st, cfg);
    c.run();
    Spent s;
    s.callLimit = callsPerRole;
    s.tokenLimit = tokens;
    s.tokensPerAnswer = tokensPerAnswer;
    s.asked = model.asked;
    // by the role that ran: a role may use the review of another one, whose name then stands in roleOutcomes()
    int recorded = 0;
    for (const auto& e : c.log().entries()) {
        if (e.event != "provider") continue;
        const int n = std::atoi(e.message.c_str());
        s.calls[e.role] += n;
        recorded += n;
    }
    if (recorded != static_cast<int>(model.asked.size())) s.calls["(calls without a role)"] = 99;
    for (const auto& e : c.log().entries()) s.offlineLogged = s.offlineLogged || (e.event == "budget" && contains(e.message, "offline"));
    return s;
}

struct Stop {
    SessionStatus status = SessionStatus::Idle;
    int calls = 0, started = 0;
    std::size_t waiting = 0;
};

std::string judgeStop(const Stop& s) {
    if (s.status != SessionStatus::Cancelled) return "the session ended as " + sessionStatusName(s.status);
    if (s.started != 1) return std::to_string(s.started) + " roles started";
    if (s.calls != 1) return std::to_string(s.calls) + " calls were made";
    if (s.waiting != 0) return "a proposal waits for approval";
    return {};
}

Stop stopDuringACall() {
    auto st = makeState();
    StandIn model;
    model.hold = true;
    SessionConfig cfg;  // the usual roles: three of them propose changes after the first call
    cfg.provider = &model;
    Coordinator c(*st, cfg);
    std::thread person([&] {
        model.waitUntilCalled();
        c.cancel();
        model.release();
    });
    Stop s;
    s.status = c.run();
    person.join();
    s.calls = static_cast<int>(model.asked.size());
    for (const auto& e : c.log().entries()) s.started += e.event == "start";
    s.waiting = st->pending().size();
    return s;
}

int limits() {
    for (int perRole : {0, 1, 2}) {
        const Spent s = session(perRole, 8192, 10);
        int most = 0;
        for (const auto& [role, n] : s.calls) most = std::max(most, n);
        const std::string verdict = judgeSpent(s);
        std::printf("calls per role %d: at most %d, %zu in the session %s\n", perRole, most, s.asked.size(), verdict.c_str());
        CHECK(verdict.empty() && most == perRole);
    }
    Spent tokens;
    for (int perRole : {1, 2})
        for (int perAnswer : {10, 25, 4096}) {
            tokens = session(perRole, 25, perAnswer);
            const std::string verdict = judgeSpent(tokens);
            std::printf("25 output tokens, answers of %d, %d call(s) per role: asked", perAnswer, perRole);
            for (int a : tokens.asked) std::printf(" %d", a);
            std::printf(" %s\n", verdict.c_str());
            CHECK(verdict.empty() && !tokens.asked.empty() && tokens.offlineLogged);
        }
    Stop stop;
    for (int i = 0; i < 20; ++i) {
        stop = stopDuringACall();
        const std::string verdict = judgeStop(stop);
        if (!verdict.empty()) std::fprintf(stderr, "stop %d: %s\n", i, verdict.c_str());
        CHECK(verdict.empty());
    }

    auto spent = session(1, 8192, 10);
    spent.calls["harmonic_analyst"] = 2;
    CHECK(rejects(judgeSpent(spent), "a role over its calls"));
    CHECK(rejects(judgeSpent({1, 25, {}, {25, 25}, 10, true}), "a request over the tokens left"));
    CHECK(rejects(judgeSpent({1, 25, {}, {25, 1}, 25, true}), "a call with no tokens left"));
    CHECK(rejects(judgeSpent({1, 25, {}, {25}, 25, false}), "a silent change to offline work"));
    for (const Stop& planted : {Stop{SessionStatus::Completed, 1, 1, 0}, Stop{SessionStatus::Cancelled, 1, 2, 0},
                                Stop{SessionStatus::Cancelled, 2, 1, 0}, Stop{SessionStatus::Cancelled, 1, 1, 1}})
        CHECK(rejects(judgeStop(planted), "a stop that is not heard"));
    std::printf("coordinator_limits_check: limits OK, 20 stops heard, 8 planted faults rejected\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(coordinator_limits_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "windows") return windows();
    if (mode == "invalid") return invalid();
    if (mode == "limits") return limits();
    std::fprintf(stderr, "usage: coordinator_limits_check windows|invalid|limits\n");
    return 2;
}
