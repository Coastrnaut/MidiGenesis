// MG-218 agent coordination: 20 documented role contracts, a deterministic coordinator over the MG-202 state (stage
// order, staging only, user approval), deterministic merge rules with footprints (first wins, invalid, whole-score
// plan revisions), re-staging of stale proposals after an approval, budgets, cancellation, bounded redacted run log,
// bounded parallel analysis equal to the sequential run. Fixtures are original inline MGL plans (PPQ 96, 4/4 = 384
// ticks per bar). The footprint oracle in this file applies the transaction independently and recounts changed notes.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) qFatal("parse: %s", describe(r.diagnostics).c_str());
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
}
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Coordination fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
constexpr Tick kBar = 384;

std::unique_ptr<orch::CompositionState> makeState(mgl::Project p = projectFrom(kFixture)) {
    auto r = orch::CompositionState::create(std::move(p));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
void approveLock(orch::CompositionState& st, const orch::LockEdit& e) {
    auto req = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    req.lockEdits = {e};
    auto s = st.stage(req);
    if (!s.ok()) qFatal("lock: %s", s.error.message.c_str());
    if (!st.approve({s.pending->id, s.pending->baseRevision, "user"}).ok()) qFatal("lock approve");
}
orch::ChangeRequest regen(const orch::Snapshot& s, const std::string& author, const std::string& track, int from, int to, std::uint64_t seed) {
    auto r = orch::requestOn(s, author, orch::ChangeKind::Transaction);
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::RegeneratePhrase;
    o.track = track;
    o.from = from;
    o.to = to;
    o.seed = seed;
    r.transaction.ops = {o};
    r.rationale = "test regeneration";
    return r;
}
orch::ChangeRequest adjust(const orch::Snapshot& s, const std::string& author, const std::string& track, int velocityOffset, std::optional<int> program = {}) {
    auto r = orch::requestOn(s, author, orch::ChangeKind::Transaction);
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::AdjustTrack;
    o.track = track;
    if (velocityOffset) o.velocityOffset = velocityOffset;
    o.program = program;
    r.transaction.ops = {o};
    return r;
}
orch::SessionProposal proposal(std::string id, std::string role, orch::SessionStage stage, std::size_t order, orch::ChangeRequest req) {
    orch::SessionProposal p;
    p.id = std::move(id);
    p.role = std::move(role);
    p.stage = stage;
    p.order = order;
    p.request = std::move(req);
    return p;
}
const orch::SessionProposal* byId(const std::vector<orch::SessionProposal>& ps, const std::string& id) {
    for (const auto& p : ps)
        if (p.id == id) return &p;
    return nullptr;
}
std::optional<orch::PendingInfo> pendingInfo(const orch::CompositionState& st, const std::string& id) {
    for (const auto& p : st.pending())
        if (p.id == id) return p;
    return std::nullopt;
}
// Counting mock provider (protocol test, not a real model).
class CountingProvider : public ai::ModelProvider {
public:
    int requests = 0;
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++requests;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.text = R"({"commentary":"Symbolic summary only.","form":[],"narrative":[]})";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.inputTokens = 100;
        r.usage.outputTokens = 10;
        return r;
    }
};
// Keeps what each request says (MG-3947). Analysis roles may ask at the same time.
class RecordingProvider : public CountingProvider {
public:
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::lock_guard<std::mutex> guard(mutex_);
        sent.push_back(req);
        return CountingProvider::send(req);
    }
    std::vector<ai::StructuredRequest> sent;

private:
    std::mutex mutex_;
};
// MG-4044: the person changes the open song while the n-th request (from 1) is under way.
class PersonAtWork : public RecordingProvider {
public:
    std::function<void(std::size_t)> during;
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        auto r = RecordingProvider::send(req);
        if (during) during(sent.size());
        return r;
    }
};
std::string said(const ai::StructuredRequest& r) {
    std::string text = r.system;
    for (const auto& t : r.turns) text += "\n" + t.text;
    return text;
}
std::vector<std::string> lockLines(const orch::Coordinator& c) {
    std::vector<std::string> out;
    for (const auto& e : c.log().entries())
        if (e.event == "locks") out.push_back(e.message);
    return out;
}
struct LockKind {
    const char* what;
    std::function<void(Composition&)> set;
};
const std::vector<LockKind>& lockKinds() {
    static const std::vector<LockKind> kinds{
        {"track", [](Composition& c) { c.tracks[0].locked = true; }},
        {"section", [](Composition& c) { c.sections[1].locked = true; }},
        {"chord", [](Composition& c) { c.chords[2].locked = true; }},
        {"note", [](Composition& c) { c.tracks[1].notes[0].locked = true; }},
        {"region", [](Composition& c) {
             RegionLock l;
             l.id = "rl1";
             l.start = 4 * kBar;
             l.end = 8 * kBar;
             l.tracks = {c.tracks[0].id};
             l.kinds = kRegionNotes;
             l.reason = "private words of the person";
             if (!setRegionLocks(c, {l}).ok()) qFatal("region");
         }}};
    return kinds;
}
std::shared_ptr<const Composition> fixtureSong(const std::function<void(Composition&)>& change = {}) {
    auto song = std::make_shared<Composition>(projectFrom(kFixture).score);
    if (change) change(*song);
    return song;
}
orch::SessionConfig oneRequestPerRole(ai::ModelProvider& provider) {
    orch::SessionConfig cfg;
    cfg.provider = &provider;
    cfg.budget.providerCallsPerSession = 32;
    return cfg;
}
// A session over the fixture, after `change` to its score; returns the requests of its roles.
std::vector<ai::StructuredRequest> requestsOver(const std::function<void(Composition&)>& change, bool withhold = false) {
    mgl::Project p = projectFrom(kFixture);
    change(p.score);
    RecordingProvider provider;
    ai::PrivacyFilteredProvider filtered(provider, {});
    auto st = makeState(std::move(p));
    orch::SessionConfig cfg;
    cfg.provider = withhold ? static_cast<ai::ModelProvider*>(&filtered) : &provider;
    orch::Coordinator(*st, cfg).run();
    return provider.sent;
}
Json logWithout(const orch::RunLog& log, const std::string& event) {
    Json a = Json::array();
    for (const auto& e : log.entries()) {
        if (e.event == event) continue;
        Json j = Json::object();
        j["role"] = e.role;
        j["stage"] = e.stage;
        j["event"] = e.event;
        j["message"] = e.message;
        a.push(j);
    }
    return a;
}
}  // namespace

class TestOrchCoordination : public QObject {
    Q_OBJECT
private slots:
    void roleContracts();
    void sessionOrderAndApproval();
    void briefWaitsForApproval();
    void deterministic();
    void parallelEqualsSequential();
    void footprints();
    void conflictingProposals();
    void coordinatorMergeStages();
    void refreshRestages();
    void budgets();
    void providerBudget();
    void cancellation();
    void logBoundsAndRedaction();
    void badConfig();
    void emptyScore();
    void pendingLimit();
    void cancelWhileAwaitingPlan();
    void rolesAreToldWhatIsLocked();
    void songWithoutLocksSendsTheSameBytes();
    void followsTheLocksOfTheOpenSong();
    void sameLocksChangeNothing();
    void parallelRolesGetTheLocksTogether();
    void lockDuringTheWorkRefusesItsChange();
    void unreadableLocksRefuseEveryChange();
};

// MG-3947: every role that asks a model says what is locked; the privacy step withholds the track name in it too.
void TestOrchCoordination::rolesAreToldWhatIsLocked() {
    // A name of the person's own: a name that only says the role, such as LEAD, is never withheld (MG-611).
    const auto lockLead = [](Composition& c) {
        c.tracks[0].name = "Evening Solo";
        c.tracks[0].locked = true;
    };
    const auto open = requestsOver(lockLead);
    QVERIFY(!open.empty());
    for (const auto& r : open) QVERIFY2(r.system.find("Locked music") != std::string::npos && r.system.find("track 'Evening Solo'") != std::string::npos, r.system.c_str());
    const auto withheld = requestsOver(lockLead, true);
    QCOMPARE(withheld.size(), open.size());
    for (const auto& r : withheld) QVERIFY2(r.system.find("Locked music") != std::string::npos && r.system.find("Evening Solo") == std::string::npos, r.system.c_str());
}

void TestOrchCoordination::songWithoutLocksSendsTheSameBytes() {
    // One locked note changes no request but for the added text: without that text both runs say the same to the model.
    std::string note;
    auto texts = [](const std::vector<ai::StructuredRequest>& requests) {
        std::vector<std::string> out;
        for (const auto& r : requests) out.push_back(r.system);
        std::sort(out.begin(), out.end());
        return out;
    };
    const auto free = texts(requestsOver([](Composition&) {}));
    auto locked = texts(requestsOver([&](Composition& c) {
        c.tracks[0].notes[0].locked = true;
        note = orch::lockNote(c);
    }));
    QVERIFY(!free.empty() && !note.empty());
    for (auto& text : locked) {
        const auto at = text.rfind(note);
        QVERIFY(at != std::string::npos && at + note.size() == text.size());
        text.resize(at);
    }
    std::sort(locked.begin(), locked.end());
    QCOMPARE(free, locked);
}

// MG-4044 AC-1: each role gets the locks as they are when it starts, set ones and removed ones, and the log names them.
void TestOrchCoordination::followsTheLocksOfTheOpenSong() {
    PersonAtWork alone;
    auto base = makeState();
    orch::Coordinator before(*base, oneRequestPerRole(alone));
    before.run();
    QVERIFY2(alone.sent.size() >= 3, "the session has too few roles that ask a model");
    const std::string song = toJson(base->current()->project.score).dump();

    for (const auto& kind : lockKinds()) {
        const auto free = fixtureSong(), locked = fixtureSong(kind.set);
        const std::string note = orch::lockNote(*locked), named = "locked from here on: " + orch::lockedMusicText(*locked, 240);
        QVERIFY(!note.empty());
        for (const bool lockedAtTheStart : {false, true}) {
            const std::string what = std::string(kind.what) + (lockedAtTheStart ? ", removed" : ", set and removed");
            auto open = lockedAtTheStart ? locked : free;
            PersonAtWork person;
            // Set while the first role works and removed while the second does; or there from the start and removed in the first.
            person.during = [&](std::size_t n) { open = n == 1 && !lockedAtTheStart ? locked : free; };
            mgl::Project p = projectFrom(kFixture);
            if (lockedAtTheStart) kind.set(p.score);
            auto st = makeState(std::move(p));
            auto cfg = oneRequestPerRole(person);
            cfg.openSong = [&open] { return open; };
            orch::Coordinator c(*st, cfg);
            QCOMPARE(c.run(), orch::SessionStatus::Completed);

            QCOMPARE(person.sent.size(), alone.sent.size());
            const std::size_t told = lockedAtTheStart ? 0 : 1;
            for (std::size_t i = 0; i < person.sent.size(); ++i)
                QVERIFY2(person.sent[i].system == alone.sent[i].system + (i == told ? note : std::string()), (what + ", request " + std::to_string(i + 1)).c_str());
            QCOMPARE(lockLines(c), (std::vector<std::string>{named, "nothing is locked any more"}));
            QVERIFY2(c.log().toJson().dump().find("private words") == std::string::npos, what.c_str());

            // The score of the session had the lock meanwhile, and nothing else ever changed in it.
            const auto then = st->snapshotAt(lockedAtTheStart ? 1 : 2);
            QVERIFY2(then && toJson(then->project.score).dump() == toJson(*locked).dump(), what.c_str());
            QCOMPARE(toJson(st->current()->project.score).dump(), song);
            const auto history = st->history();
            QCOMPARE(history.size(), std::size_t(lockedAtTheStart ? 2 : 3));
            QCOMPARE(history.back().kind, std::string("lock_update"));
            QCOMPARE(history.back().author, std::string("user"));
            // Taking over locks is no step and no call (FR-010), and costs no proposal.
            QCOMPARE(c.usage().steps, before.usage().steps);
            QCOMPARE(c.usage().providerCalls, before.usage().providerCalls);
        }
    }
}

void TestOrchCoordination::sameLocksChangeNothing() {
    for (const bool withLock : {false, true}) {
        const auto lock = withLock ? lockKinds()[0].set : [](Composition&) {};
        auto run = [&](bool follow) {
            RecordingProvider provider;
            mgl::Project p = projectFrom(kFixture);
            lock(p.score);
            auto st = makeState(std::move(p));
            auto cfg = oneRequestPerRole(provider);
            if (follow) cfg.openSong = [song = fixtureSong(lock)] { return song; };
            orch::Coordinator c(*st, cfg);
            c.run();
            std::vector<std::string> out;
            for (const auto& r : provider.sent) out.push_back(said(r));
            out.push_back(c.log().toJson().dump());
            out.push_back(std::to_string(st->history().size()));
            return std::pair(out, lockLines(c).size());
        };
        const auto alone = run(false), beside = run(true);
        QCOMPARE(beside.first, alone.first);
        QCOMPARE(beside.second, std::size_t(withLock ? 1 : 0));
    }
}

void TestOrchCoordination::parallelRolesGetTheLocksTogether() {
    auto st = makeState();
    orch::SessionConfig cfg;
    cfg.parallelWorkers = 2;
    int asked = 0;
    cfg.openSong = [&asked, song = fixtureSong(lockKinds()[0].set)] {
        ++asked;
        return song;
    };
    orch::Coordinator c(*st, cfg);
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    const auto& log = c.log().entries();
    const auto at = [&](const std::string& event) { return std::find_if(log.begin(), log.end(), [&](const auto& e) { return e.event == event; }) - log.begin(); };
    QVERIFY(at("locks") < at("parallel") && at("parallel") < at("start"));
    QCOMPARE(lockLines(c).size(), std::size_t(1));
    const auto analysis = std::count_if(c.roleOrder().begin(), c.roleOrder().end(), [](const auto& r) { return orch::coordinatorStage(r) == orch::SessionStage::Analysis; });
    QCOMPARE(asked, static_cast<int>(c.roleOrder().size()) - static_cast<int>(analysis) + 1);  // once for all of them; the review is the last
}

// MG-4044 AC-2: the song is looked at again before each role and before the review, so a lock that appears at the look after a
// role's start was set while that role worked.
void TestOrchCoordination::lockDuringTheWorkRefusesItsChange() {
    // The roles of a session: lock what the change of one of them alters, as late as its own work.
    auto base = makeState();
    orch::Coordinator before(*base, {});
    before.run();
    const auto start = base->current()->project.score;
    int tried = 0;
    for (const auto& p : before.proposals()) {
        if (p.status != orch::ProposalStatus::Staged) continue;
        const auto result = base->pendingResult(p.pendingId);
        QVERIFY(result);
        const auto locked = std::make_shared<Composition>(start);
        std::string name;
        for (std::size_t i = 0; i < start.tracks.size() && name.empty(); ++i)
            if (!(start.tracks[i] == result->project.score.tracks[i])) {
                locked->tracks[i].locked = true;
                name = start.tracks[i].name;
            }
        if (name.empty()) continue;  // changes chords only
        ++tried;
        const auto role = std::find(before.roleOrder().begin(), before.roleOrder().end(), p.role) - before.roleOrder().begin();
        for (const bool takenBack : {false, true}) {
            auto st = makeState();
            orch::SessionConfig cfg;
            int look = 0;
            const auto free = fixtureSong();
            cfg.openSong = [&]() -> std::shared_ptr<const Composition> { return ++look > role + 1 && !takenBack ? locked : free; };
            orch::Coordinator c(*st, cfg);
            QCOMPARE(c.run(), orch::SessionStatus::Completed);
            const auto* same = byId(c.proposals(), p.id);
            QVERIFY(same && same->role == p.role);
            if (takenBack) {
                QCOMPARE(same->status, orch::ProposalStatus::Staged);
                continue;
            }
            QVERIFY2(same->status == orch::ProposalStatus::NotStaged && same->pendingId.empty(), (p.role + " " + p.id).c_str());
            QVERIFY2(same->reason.find("lock") != std::string::npos && same->reason.find(name) != std::string::npos, same->reason.c_str());
            for (const auto& info : st->pending()) {
                const auto offered = st->pendingResult(info.id);
                QVERIFY(offered && orch::brokenLocks(*locked, offered->project.score).empty());
            }
        }
    }
    QVERIFY2(tried > 0, "no role changed a track");

    // Two known changes. A lock on the track, the section or the region of the first refuses it; a chord or a note elsewhere does
    // not. The second stays in each case, moves to the version with the lock, and can be approved there.
    for (const auto& kind : lockKinds()) {
        const std::string what = kind.what;
        const bool protects = what == "track" || what == "section" || what == "region";
        auto st = makeState();
        const auto s = st->current();
        orch::SessionConfig cfg;
        cfg.roles = {"harmonic_analyst", "reviewer"};
        int look = 0;
        const auto locked = fixtureSong(kind.set), free = fixtureSong();
        cfg.openSong = [&] { return ++look >= 2 ? locked : free; };
        orch::Coordinator c(*st, cfg);
        const auto first = c.submit("transition_specialist", regen(*s, "transition_specialist", "LEAD", 5, 6, 61));
        const auto second = c.submit("transition_specialist", what == "track" ? adjust(*s, "transition_specialist", "BASS", -2)
                                                                              : regen(*s, "transition_specialist", "LEAD", 1, 1, 61));
        QCOMPARE(c.run(), orch::SessionStatus::Completed);
        QCOMPARE(look, 2);
        const auto *lead = byId(c.proposals(), first), *other = byId(c.proposals(), second);
        QVERIFY(lead && other);
        QVERIFY2((lead->status == orch::ProposalStatus::NotStaged) == protects, (what + ": " + lead->reason).c_str());
        if (protects) QVERIFY2(lead->reason.find("lock") != std::string::npos, lead->reason.c_str());
        QVERIFY2(other->status == orch::ProposalStatus::Staged, (what + ": " + other->reason).c_str());
        const auto info = pendingInfo(*st, other->pendingId);
        QVERIFY(info && info->baseSequence == 2);
        QVERIFY(st->approve({info->id, info->baseRevision, "user"}).ok());
        QVERIFY(orch::brokenLocks(*locked, st->current()->project.score).empty());
        QCOMPARE(orch::lockedMusicText(st->current()->project.score, 1000), orch::lockedMusicText(*locked, 1000));
    }
}

void TestOrchCoordination::unreadableLocksRefuseEveryChange() {
    auto st = makeState();
    const auto s = st->current();
    orch::SessionConfig cfg;
    cfg.roles = {"reviewer"};
    cfg.openSong = [song = fixtureSong([](Composition& c) { c.metadata[kRegionLocksKey] = "{"; })] { return song; };
    orch::Coordinator c(*st, cfg);
    c.submit("transition_specialist", regen(*s, "transition_specialist", "LEAD", 1, 1, 61));
    c.submit("transition_specialist", regen(*s, "transition_specialist", "LEAD", 3, 3, 62));
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    QCOMPARE(c.proposals().size(), std::size_t(2));
    for (const auto& p : c.proposals()) QVERIFY2(p.status == orch::ProposalStatus::NotStaged, p.reason.c_str());
    QCOMPARE(lockLines(c).size(), std::size_t(1));
    QVERIFY2(lockLines(c).front().find("the whole song") != std::string::npos, lockLines(c).front().c_str());
}

void TestOrchCoordination::cancelWhileAwaitingPlan() {
    auto st = makeState();
    orch::SessionConfig cfg;
    orch::CompositionBrief brief;
    brief.durationSeconds = 20;
    cfg.brief = brief;
    orch::Coordinator c(*st, cfg);
    QCOMPARE(c.run(), orch::SessionStatus::AwaitingApproval);
    c.cancel();
    QCOMPARE(c.run(), orch::SessionStatus::Cancelled);
    for (const auto& e : c.log().entries()) QVERIFY(!(e.event == "start" && e.role == "harmonic_analyst"));
    QCOMPARE(st->pending().size(), std::size_t(1));  // the staged plan stays decidable
    QCOMPARE(st->pending().front().status, orch::PendingStatus::Pending);
}

void TestOrchCoordination::pendingLimit() {
    orch::StateLimits lim;
    lim.maxPending = 1;
    auto r = orch::CompositionState::create(projectFrom(kFixture), {}, lim);
    QVERIFY(r.ok());
    auto& st = *r.state;
    const auto s = st.current();
    orch::SessionConfig cfg;
    cfg.roles = {"reviewer"};
    orch::Coordinator c(st, cfg);
    c.submit("transition_specialist", regen(*s, "transition_specialist", "LEAD", 1, 1, 61));
    const auto second = c.submit("transition_specialist", adjust(*s, "transition_specialist", "BASS", -2));
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    const auto* p = byId(c.proposals(), second);
    QCOMPARE(p->decision, orch::MergeDecision::Kept);
    QCOMPARE(p->status, orch::ProposalStatus::NotStaged);
    QVERIFY2(p->reason.rfind("orch.coord.state", 0) == 0, p->reason.c_str());
    QCOMPARE(st.pending().size(), std::size_t(1));
}

void TestOrchCoordination::roleContracts() {
    const auto& ps = orch::builtinRoleProfiles();
    QVERIFY2(ps.size() >= 20, std::to_string(ps.size()).c_str());
    std::set<std::string> ids;
    const std::set<std::string> stages = {"plan", "analysis", "proposal", "critique", "revision", "review", "coordination"};
    for (const auto& p : ps) {
        QVERIFY(orch::isValidAuthor(p.id) && p.id != "user");
        QVERIFY2(ids.insert(p.id).second, p.id.c_str());
        QVERIFY2(!p.title.empty() && !p.responsibilities.empty() && !p.inputs.empty() && !p.outputs.empty() && !p.limits.empty(), p.id.c_str());
        QVERIFY2(stages.count(p.stage), p.id.c_str());
    }
    for (const char* id : {"reviewer", "rhythmic_analyst", "harmonic_analyst", "mix_texture_reviewer", "coordinator"}) {
        const auto* p = orch::findRoleProfile(id);
        QVERIFY2(p, id);
        QVERIFY2(!p->proposesChanges, id);  // analysis-only roles propose nothing
    }
    QVERIFY(!orch::findRoleProfile("independent_critic")->proposesChanges);
    for (const auto& id : orch::coordinatorRoles()) {
        const auto* p = orch::findRoleProfile(id);
        QVERIFY2(p, id.c_str());
        QCOMPARE(orch::sessionStageName(*orch::coordinatorStage(id)), p->stage);
    }
    // MG-1589: the five opt-in specialists run in the proposal stage (no longer "contract only").
    for (const char* id : {"harmony_specialist", "percussion_specialist", "counterpoint_specialist", "expression_specialist", "genre_specialist"})
        QVERIFY2(orch::coordinatorStage(id) == orch::SessionStage::Proposal, id);
    // MG-614: the generation specialists are runnable in the proposal stage but not part of the default session.
    for (const char* id : {"form_specialist", "melody_specialist", "bass_specialist", "rhythm_specialist", "orchestrator"}) {
        QVERIFY2(orch::coordinatorStage(id) == orch::SessionStage::Proposal, id);
        const auto d = orch::defaultSessionRoles();
        QVERIFY2(std::find(d.begin(), d.end(), id) == d.end(), id);
    }
}

void TestOrchCoordination::sessionOrderAndApproval() {
    auto st = makeState();
    const auto before = st->current()->contentRevision;
    orch::Coordinator c(*st, {});
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    QCOMPARE(st->current()->contentRevision, before);  // nothing applied without approval
    QCOMPARE(st->history().size(), std::size_t(1));
    std::vector<std::string> started;
    for (const auto& e : c.log().entries())
        if (e.event == "start") started.push_back(e.role);
    QCOMPARE(started, c.roleOrder());
    auto expected = orch::defaultSessionRoles();
    QCOMPARE(c.roleOrder(), expected);
    QVERIFY(!c.findings().empty());
    for (const auto& p : c.proposals()) {
        QVERIFY(p.request.author == p.role);
        if (p.status == orch::ProposalStatus::Staged) {
            QCOMPARE(p.decision, orch::MergeDecision::Kept);
            const auto info = pendingInfo(*st, p.pendingId);
            QVERIFY(info && info->author == p.role && info->status == orch::PendingStatus::Pending);
        } else {
            QVERIFY(p.decision != orch::MergeDecision::Kept || !p.reason.empty());
        }
    }
    QCOMPARE(c.log().entries().back().event, std::string("status"));
    const auto staged = std::count_if(c.proposals().begin(), c.proposals().end(), [](const auto& p) { return p.status == orch::ProposalStatus::Staged; });
    QVERIFY(staged >= 1);
    QCOMPARE(st->pending().size(), static_cast<std::size_t>(staged));
    QCOMPARE(c.run(), orch::SessionStatus::Completed);  // a finished session does not run again
}

void TestOrchCoordination::briefWaitsForApproval() {
    auto st = makeState();
    orch::SessionConfig cfg;
    orch::CompositionBrief brief;
    brief.genre = "synthwave";
    brief.durationSeconds = 30;
    cfg.brief = brief;
    orch::Coordinator c(*st, cfg);
    QCOMPARE(c.roleOrder().front(), std::string("lead_composer"));
    QCOMPARE(c.run(), orch::SessionStatus::AwaitingApproval);
    const auto pend = st->pending();
    QCOMPARE(pend.size(), std::size_t(1));
    QCOMPARE(pend.front().author, std::string("lead_composer"));
    QCOMPARE(pend.front().kind, orch::ChangeKind::PlanRevision);
    QCOMPARE(c.run(), orch::SessionStatus::AwaitingApproval);  // still waiting
    QVERIFY(st->approve({pend.front().id, pend.front().baseRevision, "user"}).ok());
    const auto planned = st->current()->contentRevision;
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    QCOMPARE(st->current()->contentRevision, planned);
    bool analysed = false;
    for (const auto& e : c.log().entries())
        if (e.role == "harmonic_analyst" && e.event == "start") analysed = true;
    QVERIFY(analysed);
    for (const auto& p : c.proposals())
        if (p.status == orch::ProposalStatus::Staged) QCOMPARE(pendingInfo(*st, p.pendingId)->baseSequence, st->current()->sequence);

    // a rejected plan: the session continues on the unchanged score
    auto st2 = makeState();
    orch::Coordinator c2(*st2, cfg);
    QCOMPARE(c2.run(), orch::SessionStatus::AwaitingApproval);
    QVERIFY(st2->reject(st2->pending().front().id).ok());
    QCOMPARE(c2.run(), orch::SessionStatus::Completed);
    QCOMPARE(st2->history().size(), std::size_t(1));
}

void TestOrchCoordination::deterministic() {
    auto a = makeState();
    auto b = makeState();
    orch::Coordinator ca(*a, {});
    orch::Coordinator cb(*b, {});
    ca.run();
    cb.run();
    QCOMPARE(ca.toJson().dump(), cb.toJson().dump());
    QCOMPARE(ca.log().toJson().dump(), cb.log().toJson().dump());
}

void TestOrchCoordination::parallelEqualsSequential() {
    auto s1 = makeState();
    orch::Coordinator seq(*s1, {});
    seq.run();
    for (int workers : {2, 4}) {
        auto s = makeState();
        orch::SessionConfig cfg;
        cfg.parallelWorkers = workers;
        orch::Coordinator par(*s, cfg);
        QCOMPARE(par.run(), orch::SessionStatus::Completed);
        QCOMPARE(logWithout(par.log(), "parallel").dump(), logWithout(seq.log(), "parallel").dump());
        QCOMPARE(par.findings().size(), seq.findings().size());
        QCOMPARE(par.proposals().size(), seq.proposals().size());
        for (std::size_t i = 0; i < par.proposals().size(); ++i) {
            QCOMPARE(par.proposals()[i].decision, seq.proposals()[i].decision);
            QCOMPARE(par.proposals()[i].footprint.describe(), seq.proposals()[i].footprint.describe());
        }
    }
}

void TestOrchCoordination::footprints() {
    auto st = makeState();
    const auto s = st->current();
    const auto req = regen(*s, "transition_specialist", "LEAD", 2, 3, 77);
    std::string why;
    const auto fp = orch::footprintOf(*s, req, &why);
    QVERIFY2(why.empty(), why.c_str());
    QVERIFY(!fp.whole && !fp.cells.empty());
    // oracle: apply independently and recount changed notes by content per track and bar
    mgl::Project copy = s->project;
    auto tx = req.transaction;
    tx.baseRevision = s->contentRevision;
    const auto receipt = mgl::applyTransaction(copy, tx);
    QVERIFY(receipt.ok);
    std::set<std::pair<std::string, int>> oracle;
    for (std::size_t i = 0; i < s->project.score.tracks.size(); ++i) {
        using K = std::tuple<Tick, int, Tick, int>;
        std::multiset<K> a, b;
        for (const auto& n : s->project.score.tracks[i].notes) a.insert({n.start, n.pitch, n.duration, n.velocity});
        for (const auto& n : copy.score.tracks[i].notes) b.insert({n.start, n.pitch, n.duration, n.velocity});
        std::vector<K> diff;
        std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(diff));
        for (const auto& k : diff) oracle.insert({s->project.score.tracks[i].name, static_cast<int>(std::get<0>(k) / kBar) + 1});
    }
    QVERIFY(!oracle.empty());
    for (const auto& cell : oracle) QVERIFY2(fp.cells.count(cell), (cell.first + "@" + std::to_string(cell.second)).c_str());
    for (const auto& cell : fp.cells) QVERIFY(cell.first == "LEAD" && cell.second >= 2 && cell.second <= 3);
    // overlap rules
    orch::Footprint other;
    other.cells = {{"LEAD", 3}};
    QVERIFY(!orch::overlapCells(fp, other).empty() || !fp.cells.count({"LEAD", 3}));
    orch::Footprint trackWide;
    trackWide.tracks = {"LEAD"};
    QVERIFY(!orch::overlapCells(fp, trackWide).empty());
    orch::Footprint bass;
    bass.cells = {{"BASS", 2}};
    QVERIFY(orch::overlapCells(fp, bass).empty());
    orch::Footprint whole;
    whole.whole = true;
    QCOMPARE(orch::overlapCells(whole, bass), std::vector<std::string>{"*"});
}

void TestOrchCoordination::conflictingProposals() {
    auto st = makeState();
    const auto s = st->current();
    // revision stage proposal submitted first, proposal stage proposal second: the proposal stage wins (stage order)
    auto merged = orch::mergeProposals(*s, {proposal("s1", "revision_specialist", orch::SessionStage::Revision, 0, regen(*s, "revision_specialist", "LEAD", 2, 3, 11)),
                                            proposal("s2", "transition_specialist", orch::SessionStage::Proposal, 1, regen(*s, "transition_specialist", "LEAD", 2, 3, 12)),
                                            proposal("s3", "revision_specialist", orch::SessionStage::Revision, 2, adjust(*s, "revision_specialist", "BASS", -5))});
    QCOMPARE(merged.size(), std::size_t(3));
    QCOMPARE(merged[0].id, std::string("s2"));
    QCOMPARE(byId(merged, "s2")->decision, orch::MergeDecision::Kept);
    const auto* s1 = byId(merged, "s1");
    QCOMPARE(s1->decision, orch::MergeDecision::Conflict);
    QVERIFY2(s1->reason.find("s2") != std::string::npos && s1->reason.find("LEAD@") != std::string::npos && s1->reason.find("first wins") != std::string::npos,
             s1->reason.c_str());
    QCOMPARE(byId(merged, "s3")->decision, orch::MergeDecision::Kept);  // other track

    // same stage: submission order decides; swapping it swaps the winner
    auto x = proposal("a", "transition_specialist", orch::SessionStage::Proposal, 0, regen(*s, "transition_specialist", "LEAD", 2, 3, 21));
    auto y = proposal("b", "music_theorist", orch::SessionStage::Proposal, 1, regen(*s, "music_theorist", "LEAD", 3, 4, 22));
    auto m1 = orch::mergeProposals(*s, {x, y});
    QCOMPARE(byId(m1, "a")->decision, orch::MergeDecision::Kept);
    QCOMPARE(byId(m1, "b")->decision, orch::MergeDecision::Conflict);
    std::swap(x.order, y.order);
    auto m2 = orch::mergeProposals(*s, {x, y});
    QCOMPARE(byId(m2, "b")->decision, orch::MergeDecision::Kept);
    QCOMPARE(byId(m2, "a")->decision, orch::MergeDecision::Conflict);
    QCOMPARE(orch::mergeProposals(*s, {y, x}).front().id, std::string("b"));  // input order irrelevant

    // a plan revision is whole-score and conflicts with everything after it
    auto plan = orch::requestOn(*s, "lead_composer", orch::ChangeKind::PlanRevision);
    plan.plan = s->project.plan;
    auto m3 = orch::mergeProposals(*s, {proposal("p", "lead_composer", orch::SessionStage::Plan, 1, plan),
                                        proposal("q", "transition_specialist", orch::SessionStage::Proposal, 0, adjust(*s, "transition_specialist", "BASS", -5))});
    QVERIFY(byId(m3, "p")->footprint.whole);
    QCOMPARE(byId(m3, "p")->decision, orch::MergeDecision::Kept);
    QCOMPARE(byId(m3, "q")->decision, orch::MergeDecision::Conflict);

    // a proposal touching locked material is invalid and never kept
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "LEAD";
    approveLock(*st, e);
    const auto s2 = st->current();
    auto m4 = orch::mergeProposals(*s2, {proposal("l", "transition_specialist", orch::SessionStage::Proposal, 0, regen(*s2, "transition_specialist", "LEAD", 2, 3, 5))});
    QCOMPARE(m4.front().decision, orch::MergeDecision::Invalid);
    QVERIFY(!m4.front().reason.empty());
}

void TestOrchCoordination::coordinatorMergeStages() {
    auto st = makeState();
    const auto s = st->current();
    orch::SessionConfig cfg;
    cfg.roles = {"reviewer"};
    orch::Coordinator c(*st, cfg);
    c.submit("revision_specialist", regen(*s, "revision_specialist", "LEAD", 2, 3, 31), "lead window");
    c.submit("transition_specialist", regen(*s, "transition_specialist", "LEAD", 3, 3, 32), "lead bar 3");
    c.submit("transition_specialist", adjust(*s, "transition_specialist", "BASS", -4), "bass softer");
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    int staged = 0, conflicts = 0;
    for (const auto& p : c.proposals()) {
        if (p.status == orch::ProposalStatus::Staged) ++staged;
        if (p.decision == orch::MergeDecision::Conflict) {
            ++conflicts;
            QCOMPARE(p.role, std::string("revision_specialist"));
            QVERIFY(p.reason.find("LEAD@3") != std::string::npos);
        }
    }
    QCOMPARE(staged, 2);
    QCOMPARE(conflicts, 1);
    QCOMPARE(st->pending().size(), std::size_t(2));
    QCOMPARE(st->history().size(), std::size_t(1));
}

void TestOrchCoordination::refreshRestages() {
    auto st = makeState();
    const auto s = st->current();
    orch::SessionConfig cfg;
    cfg.roles = {"reviewer"};
    orch::Coordinator c(*st, cfg);
    const auto idA = c.submit("transition_specialist", regen(*s, "transition_specialist", "LEAD", 1, 2, 41));
    const auto idB = c.submit("transition_specialist", adjust(*s, "transition_specialist", "BASS", -6));
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    QCOMPARE(st->pending().size(), std::size_t(2));
    // the user approves an unrelated change of their own on BASS
    auto user = st->stage(adjust(*s, "user", "BASS", 0, 33));
    QVERIFY(user.ok());
    QVERIFY(st->approve({user.pending->id, user.pending->baseRevision, "user"}).ok());
    const auto oldA = byId(c.proposals(), idA)->pendingId;
    QCOMPARE(c.refresh(), std::size_t(1));
    const auto* a = byId(c.proposals(), idA);
    const auto* b = byId(c.proposals(), idB);
    QCOMPARE(a->status, orch::ProposalStatus::Restaged);
    QVERIFY(a->pendingId != oldA);
    QCOMPARE(pendingInfo(*st, oldA)->status, orch::PendingStatus::Rejected);
    QCOMPARE(pendingInfo(*st, a->pendingId)->baseSequence, st->current()->sequence);
    QCOMPARE(b->status, orch::ProposalStatus::Withdrawn);
    QVERIFY(b->reason.find("overlaps") != std::string::npos);
    QVERIFY(st->approve({a->pendingId, pendingInfo(*st, a->pendingId)->baseRevision, "user"}).ok());
    QCOMPARE(c.refresh(), std::size_t(0));
    QCOMPARE(byId(c.proposals(), idA)->status, orch::ProposalStatus::Applied);
}

void TestOrchCoordination::budgets() {
    auto st = makeState();
    orch::SessionConfig cfg;
    cfg.budget.maxSteps = 2;
    orch::Coordinator c(*st, cfg);
    QCOMPARE(c.run(), orch::SessionStatus::BudgetExhausted);
    QCOMPARE(c.usage().steps, 2);
    QVERIFY(!c.usage().skippedRoles.empty());
    bool logged = false;
    for (const auto& e : c.log().entries())
        if (e.event == "budget") logged = true;
    QVERIFY(logged);

    auto st2 = makeState();
    const auto s = st2->current();
    orch::SessionConfig one;
    one.roles = {"reviewer"};
    one.budget.proposalsPerSession = 1;
    orch::Coordinator c2(*st2, one);
    c2.submit("transition_specialist", regen(*s, "transition_specialist", "LEAD", 1, 1, 51));
    c2.submit("transition_specialist", adjust(*s, "transition_specialist", "BASS", -3));
    c2.run();
    int over = 0;
    for (const auto& p : c2.proposals())
        if (p.decision == orch::MergeDecision::OverBudget) ++over;
    QCOMPARE(over, 1);
    QCOMPARE(st2->pending().size(), std::size_t(1));

    auto st3 = makeState();
    orch::SessionConfig few;
    few.budget.findingsPerSession = 3;
    orch::Coordinator c3(*st3, few);
    c3.run();
    QVERIFY(c3.findings().size() <= 3);
}

void TestOrchCoordination::providerBudget() {
    {
        CountingProvider mock;
        auto st = makeState();
        orch::SessionConfig cfg;
        cfg.provider = &mock;
        orch::Coordinator c(*st, cfg);
        c.run();
        QVERIFY(mock.requests >= 1);  // the provider path is exercised
        QVERIFY(mock.requests <= cfg.budget.providerCallsPerSession);
        QCOMPARE(c.usage().providerCalls, mock.requests);
    }
    {
        CountingProvider mock;
        auto st = makeState();
        orch::SessionConfig cfg;
        cfg.provider = &mock;
        cfg.budget.providerCallsPerSession = 1;
        orch::Coordinator c(*st, cfg);
        c.run();
        QVERIFY(mock.requests <= 1);
        bool offlineLogged = false;
        for (const auto& e : c.log().entries())
            if (e.event == "budget" && e.message.find("offline") != std::string::npos) offlineLogged = true;
        QVERIFY(offlineLogged);
    }
    {
        CountingProvider mock;
        auto st = makeState();
        orch::SessionConfig cfg;
        cfg.provider = &mock;
        cfg.budget.providerCallsPerSession = 0;
        orch::Coordinator c(*st, cfg);
        c.run();
        QCOMPARE(mock.requests, 0);
    }
    {
        CountingProvider mock;
        auto st = makeState();
        orch::SessionConfig cfg;
        cfg.provider = &mock;
        cfg.parallelWorkers = 3;  // parallel analysis runs offline
        cfg.roles = {"harmonic_analyst", "rhythmic_analyst", "mix_texture_reviewer"};
        orch::Coordinator c(*st, cfg);
        c.run();
        QCOMPARE(mock.requests, 0);
    }
}

void TestOrchCoordination::cancellation() {
    auto st = makeState();
    orch::Coordinator c(*st, {});
    c.cancel();
    QVERIFY(c.cancelRequested());
    QCOMPARE(c.run(), orch::SessionStatus::Cancelled);
    for (const auto& e : c.log().entries()) QVERIFY(e.event != "start");
    QVERIFY(st->pending().empty());
    QCOMPARE(c.run(), orch::SessionStatus::Cancelled);
}

void TestOrchCoordination::logBoundsAndRedaction() {
    orch::RunLog log;
    log.add("coordinator", "review", "note", std::string(1000, 'x'));
    QVERIFY(log.entries().front().message.size() <= orch::kMaxRunLogMessageBytes);
    log.add("coordinator", "review", "note", "provider key sk-abcdefghijklmnopqrstu leaked");
    QCOMPARE(log.entries().back().message, std::string("[redacted]"));
    log.add("coordinator", "review", "note", "path C:\\Users\\someone\\song.mid");
    QCOMPARE(log.entries().back().message, std::string("[redacted]"));
    for (int i = 0; i < 700; ++i) log.add("coordinator", "review", "note", "entry " + std::to_string(i));
    QCOMPARE(log.entries().size(), orch::kMaxRunLogEntries);
    QCOMPARE(log.entries().back().event, std::string("truncated"));
    QVERIFY(log.dropped() > 0);
    QVERIFY(log.entries().back().message.find(std::to_string(log.dropped())) != std::string::npos);

    // a real session log stays within bounds and contains no path or key text
    auto st = makeState();
    orch::Coordinator c(*st, {});
    c.run();
    QVERIFY(c.log().entries().size() <= orch::kMaxRunLogEntries);
    for (const auto& e : c.log().entries()) {
        QVERIFY(e.message.size() <= orch::kMaxRunLogMessageBytes);
        QVERIFY(orch::RunLog::sanitize(e.message) == e.message);
    }
}

void TestOrchCoordination::badConfig() {
    auto bad = [](orch::SessionConfig cfg) {
        auto r = orch::validateSessionConfig(cfg);
        if (!r) return false;
        auto st = makeState();
        orch::Coordinator c(*st, cfg);
        return c.run() == orch::SessionStatus::Failed && c.error().rfind("orch.coord.bad_config", 0) == 0 && st->pending().empty();
    };
    QVERIFY(!orch::validateSessionConfig({}));
    orch::SessionConfig a;
    a.roles = {"no_such_role"};
    QVERIFY(bad(a));
    orch::SessionConfig b;
    b.roles = {"counterpoint_specialist"};  // MG-1589: an opt-in specialist alone is a valid session now
    QVERIFY(!orch::validateSessionConfig(b));
    orch::SessionConfig c0;
    c0.budget.maxSteps = 0;
    QVERIFY(bad(c0));
    orch::SessionConfig c33;
    c33.budget.maxSteps = 33;
    QVERIFY(bad(c33));
    orch::SessionConfig w;
    w.parallelWorkers = 5;
    QVERIFY(bad(w));
    orch::SessionConfig d;
    d.roles = {"harmonic_analyst", "harmonic_analyst"};
    QVERIFY(bad(d));
    orch::SessionConfig r;
    r.roles = {"revision_specialist"};  // needs the independent critic first
    QVERIFY(bad(r));
    orch::SessionConfig br;
    br.roles = {"harmonic_analyst"};
    br.brief = orch::CompositionBrief{};
    QVERIFY(bad(br));  // a brief needs lead_composer
    orch::SessionConfig nl;
    nl.roles = {"lead_composer"};
    QVERIFY(bad(nl));  // lead_composer needs a brief
    orch::SessionConfig neg;
    neg.budget.providerCallsPerRole = -1;
    QVERIFY(bad(neg));
    orch::SessionConfig th;
    th.criticThreshold = 0;
    QVERIFY(bad(th));
}

void TestOrchCoordination::emptyScore() {
    auto st = makeState(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK LD { ROLE lead }\n"));
    orch::Coordinator c(*st, {});
    QCOMPARE(c.run(), orch::SessionStatus::Completed);
    QVERIFY(st->pending().empty());
    for (const auto& p : c.proposals()) QVERIFY(p.status != orch::ProposalStatus::Staged);
}

MG_QTEST_GUILESS_MAIN(test_orch_coordination, TestOrchCoordination)
#include "test_orch_coordination.moc"
