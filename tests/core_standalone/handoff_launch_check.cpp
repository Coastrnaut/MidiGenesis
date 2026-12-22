// MG-2518 (R8-245, extends MG-461): handed-off work launches on its approved route, and its first result says so.
// Qt-free (links mg_core only). Over the MG-367 session fixture (memory store) with two scripted providers of kind Mock
// that count their sends; nothing is sent anywhere.
//   ac01: after a handoff from route A to route B, continuing every task through launchAssignedTask never re-sends the
//         done task, leaves the running one alone, sends the queued one once to B and never to A; unresolved,
//         unconfigured and unconsented routes are refused with nothing sent; an offline handoff launches with no
//         provider; planted: a launcher that reads the pre-handoff profile sends to A and fails the route check.
//   ac02: the approval records the exact scope and its hash; the first result after the handoff names route B, the
//         approval, the assignment version and the scope hash, never the old route; a stale named approval is refused;
//         results without a handoff keep the earlier record shape; a budget refusal from the work fails the task with no
//         retry; planted: a result without the stamp fails the provenance check.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/session_gate.h"
#include "midigenesis/orchestration/task_launch.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define HL_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

const HandoffTarget kA{"pp_00112233aabbccdd", "route A test profile", "model-a"};
const HandoffTarget kB{"pp_aabbccddeeff0011", "route B test profile", "model-b"};

class CountingProvider : public ai::ModelProvider {
public:
    explicit CountingProvider(std::string n) : name_(std::move(n)) {}
    std::string name() const override { return name_; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c = ai::offlineCapabilities();
        c.kind = ai::ProviderKind::Mock;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.providerName = name_;
        r.providerKind = ai::ProviderKind::Mock;
        r.isMock = true;
        return r;
    }
    int sends = 0;

private:
    std::string name_;
};

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    SessionId sid;
    std::string error;
    CountingProvider provA{"model-a"}, provB{"model-b"};
    int pitch = 70;
    World() {
        song.emplace(WorkspaceService::create(store, "launch", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) error = "seed";
        sessions.emplace(store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, SessionMode::Guided, "main");
        if (!s.ok()) error = s.error().code;
        else sid = s.value();
        ProviderBudgetLedger ledger(store, ids);
        BudgetLimitValues limits;
        limits.maxRequests = 20;
        if (!ledger.openSession("song-1", limits).ok()) error = "budget";
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a);
    }
    SessionTaskView task(const std::string& key) { return *sessions->load(sid).value().task(key); }
    std::string bassRole() { return task("bass@s01").record.role; }
    Result<HandoffResult> handoff(const HandoffTarget& t, std::vector<std::string> keys = {}) {
        return applyHandoff(*song, *sessions, HandoffScope{sid, bassRole(), std::move(keys)}, t, "song-1", !t.offline(), TaskActor::user(), ids);
    }
    ProviderResolver resolver() {
        return [this](std::string_view profile) -> ai::ModelProvider* {
            if (profile == kA.profile) return &provA;
            if (profile == kB.profile) return &provB;
            return nullptr;
        };
    }
    // The role work: one send to the given provider (if any), then a scripted bass note in the task's bars.
    LaunchWork work(const std::string& key) {
        return [this, key](const ws::Snapshot& base, ai::ModelProvider* provider) -> Result<IngestResult> {
            if (provider) {
                ai::StructuredRequest req;
                req.turns = {{"user", "bass"}};
                req.maxTokens = 16;
                (void)provider->send(req);
            }
            const int from = key == "bass@s01" ? 1 : key == "bass@s02" ? 5 : 13;
            NotePatch p;
            p.add = {NoteAdd{"Bass", pitch++, (from - 1) * mgtest::kModeBar + 960, 240, 90}};
            return checkNotePatch(base.envelope.score, IngestScope::bars(task(key).record.role, from, from + 3, {"Bass"}), p);
        };
    }
    Result<LaunchResult> launch(const std::string& key, bool consent = true, std::optional<std::string> approval = std::nullopt) {
        return launchAssignedTask(*song, *sessions, LaunchRequest{sid, key, std::move(approval), consent}, resolver(), work(key), ids);
    }
};

// AC-1: the queued task went to B once, nothing went to A.
std::string routeVerdict(int sendsA, int sendsB) {
    if (sendsA != 0) return "a request went to the route the person moved away from";
    if (sendsB != 1) return "the moved task was not sent once to its new route";
    return "";
}

// AC-2: the first result after the handoff names the approved scope and the new route only.
std::string stampVerdict(const orch::CandidateRecord& rec, const HandoffApproval& a, const std::string& oldProfile) {
    if (!rec.provenance.handoff) return "the result carries no handoff stamp";
    const auto* m = a.find(rec.task);
    if (!m) return "the approval does not list the task";
    if (rec.provenance.handoff->approval != a.approval || rec.provenance.handoff->assignmentVersion != m->assignmentVersion ||
        rec.provenance.handoff->scopeSha256 != a.scopeSha256)
        return "the stamp does not equal the approval";
    if (rec.provenance.providerProfile != a.targetProfile) return "the result does not name the approved route";
    if (candidateRecordToJson(rec)["provenance"].dump().find(oldProfile) != std::string::npos) return "the provenance names the old route";
    return "";
}

std::string ac01() {
    World w;
    HL_CHECK(w.error.empty());
    HL_CHECK(findRoleProfile(w.bassRole()) && findRoleProfile(w.bassRole())->mayUseProvider);
    // Every bass task on route A, then bass@s01 done, bass@s02 running, bass@s03 queued.
    auto onA = w.handoff(kA);
    HL_CHECK(onA.ok() && onA->switched.size() == 3);
    HL_CHECK(w.move("bass@s01", TaskState::Ready).ok() && w.move("bass@s01", TaskState::Running).ok() && w.move("bass@s01", TaskState::Succeeded).ok());
    HL_CHECK(w.move("bass@s02", TaskState::Ready).ok() && w.move("bass@s02", TaskState::Running).ok());
    auto onB = w.handoff(kB);
    HL_CHECK(onB.ok() && onB->switched.size() == 1 && onB->switched[0].task == w.task("bass@s03").record.id);
    const auto census = requestCensus(w.store).value();

    // Continue every task.
    auto done = w.launch("bass@s01");
    HL_CHECK(!done.ok() && done.error().code == "orch.launch.done" && done.error().message.find("never sent again") != std::string::npos);
    auto running = w.launch("bass@s02");
    HL_CHECK(!running.ok() && running.error().code == "orch.launch.in_progress");
    HL_CHECK(w.provA.sends == 0 && w.provB.sends == 0);
    auto queued = w.launch("bass@s03");
    HL_CHECK(queued.ok() && queued->profile == kB.profile && queued->model == "model-b" && queued->mock);
    HL_CHECK(routeVerdict(w.provA.sends, w.provB.sends).empty());
    HL_CHECK(w.task("bass@s03").state == TaskState::WaitingApproval);
    HL_CHECK(w.task("bass@s01").state == TaskState::Succeeded && w.task("bass@s02").state == TaskState::Running);
    HL_CHECK(requestCensus(w.store).value() == census);  // the launcher itself journals nothing
    auto again = w.launch("bass@s03");
    HL_CHECK(!again.ok() && again.error().code == "orch.launch.in_progress" && w.provB.sends == 1);

    // Refusals before any send.
    {
        World u;
        HL_CHECK(u.error.empty() && u.handoff(kB).ok());
        // An unresolved request of the task: dispatched, then the crash (the journal marks the task uncertain).
        HL_CHECK(u.move("bass@s01", TaskState::Ready).ok());
        RequestJournal journal(u.store, u.ids, mgtest::StepClock{});
        IntentInput in;
        in.task = u.task("bass@s01").record.id;
        in.requestDigest = std::string(64, 'c');
        in.reserveMicros = 10;
        auto intent = journal.recordIntent(in);
        HL_CHECK(intent.ok() && journal.beginDispatch(intent->attempt).ok() && journal.recover().ok());
        auto unresolved = u.launch("bass@s01");
        HL_CHECK(!unresolved.ok() && unresolved.error().code == "orch.launch.unresolved");
        // Consent withdrawn.
        auto noConsent = u.launch("bass@s02", false);
        HL_CHECK(!noConsent.ok() && noConsent.error().code == "orch.launch.consent");
        // An unconfigured route: no fallback.
        auto none = launchAssignedTask(*u.song, *u.sessions, LaunchRequest{u.sid, "bass@s02", std::nullopt, true},
                                       [](std::string_view) -> ai::ModelProvider* { return nullptr; }, u.work("bass@s02"), u.ids);
        HL_CHECK(!none.ok() && none.error().code == "orch.launch.not_configured");
        auto missing = u.launch("nosuch@s01");
        HL_CHECK(!missing.ok() && missing.error().code == "orch.launch.not_found");
        HL_CHECK(u.provA.sends == 0 && u.provB.sends == 0);
        HL_CHECK(u.task("bass@s02").state == TaskState::Queued);
    }
    // An offline handoff launches with no provider and no consent.
    {
        World o;
        HL_CHECK(o.error.empty() && o.handoff(kA).ok());
        auto off = o.handoff(HandoffTarget{}, {"bass@s03"});
        HL_CHECK(off.ok() && off->switched.size() == 1);
        int resolves = 0;
        auto r = launchAssignedTask(*o.song, *o.sessions, LaunchRequest{o.sid, "bass@s03", std::nullopt, false},
                                    [&](std::string_view) -> ai::ModelProvider* { ++resolves; return nullptr; }, o.work("bass@s03"), o.ids);
        HL_CHECK(r.ok() && r->profile == kOfflineProfile && r->model == "native" && !r->mock && resolves == 0);
        HL_CHECK(o.provA.sends == 0 && o.provB.sends == 0);
        HL_CHECK(r->stamp && r->stamp->approval == off->approval->approval);
    }
    // Planted: a launcher that reads the pre-handoff profile (the MG-461 synthetic runner's view) sends to A.
    {
        World p;
        HL_CHECK(p.error.empty() && p.handoff(kA).ok());
        auto b = p.handoff(kB, {"bass@s03"});
        HL_CHECK(b.ok() && b->approval && b->approval->moved.size() == 1);
        ai::ModelProvider* stale = p.resolver()(b->approval->moved[0].fromProfile);
        HL_CHECK(stale == &p.provA);
        ai::StructuredRequest req;
        req.turns = {{"user", "bass"}};
        (void)stale->send(req);
        HL_CHECK(!routeVerdict(p.provA.sends, p.provB.sends).empty());
    }
    return "";
}

std::string ac02() {
    World w;
    HL_CHECK(w.error.empty());
    auto first = w.handoff(kA);
    HL_CHECK(first.ok() && first->approval && first->approval->moved.size() == 3);
    auto second = w.handoff(kB, {"bass@s02"});
    HL_CHECK(second.ok() && second->approval && second->approval->moved.size() == 1);  // only the moved task
    const HandoffApproval& a1 = *first->approval;
    const HandoffApproval& a2 = *second->approval;

    // The stored approvals equal the returned ones; the hash is an independent SHA-256 of the scope JSON.
    auto stored = handoffApprovals(w.store, w.sid);
    HL_CHECK(stored.ok() && stored->size() == 2 && stored->at(0) == a1 && stored->at(1) == a2);
    {
        auto rd = w.store.read();
        auto ev = rd.value()->eventsFor(w.sid.str());
        int n = 0;
        for (const auto& e : ev.value()) {
            if (e.kind != kHandoffAppliedEvent) continue;
            ++n;
            auto j = Json::parse(e.payload);
            HL_CHECK(j.ok() && sha256Hex(j.value()["scope"].dump()) == j.value()["scope_sha256"].asString());
            std::set<std::string> top, scope, moved;
            for (const auto& [k, v] : j.value().asObject()) top.insert(k);
            for (const auto& [k, v] : j.value()["scope"].asObject()) scope.insert(k);
            for (const auto& [k, v] : j.value()["scope"]["moved"].asArray()[0].asObject()) moved.insert(k);
            HL_CHECK((top == std::set<std::string>{"actor", "approval", "at", "schema", "scope", "scope_sha256"}));
            HL_CHECK((scope == std::set<std::string>{"budget", "keys", "moved", "role", "session", "target"}));
            HL_CHECK((moved == std::set<std::string>{"assignment_version", "base_revision", "context_sha256", "from_profile", "key", "task"}));
            HL_CHECK(e.payload.find("driving bass line") == std::string::npos && e.payload.find("sk-") == std::string::npos &&
                     e.payload.find(":\\\\") == std::string::npos && e.payload.find("/Users/") == std::string::npos);  // FR-010
        }
        HL_CHECK(n == 2);
    }
    HL_CHECK(a2.scopeSha256 == sha256Hex(handoffScopeJson(a2).dump()) && a2.targetProfile == kB.profile && a2.moved[0].fromProfile == kA.profile);

    // The first result after the handoff: route B, the approval, the version and the hash, never the old route.
    auto r2 = w.launch("bass@s02");
    HL_CHECK(r2.ok() && r2->stamp && r2->stamp->approval == a2.approval);
    HL_CHECK(stampVerdict(r2->stored.record, a2, kA.profile).empty());
    HL_CHECK(r2->stored.record.provenance.mock && r2->stored.record.provenance.model == "model-b");
    {
        auto back = candidateRecordFromJson(candidateRecordToJson(r2->stored.record));
        HL_CHECK(back.ok() && back->provenance == r2->stored.record.provenance);
        const Json h = candidateRecordToJson(r2->stored.record)["provenance"]["handoff"];
        HL_CHECK(h["approval"].asString() == a2.approval && h["assignment_version"].asInt() == a2.moved[0].assignmentVersion &&
                 h["scope_sha256"].asString() == a2.scopeSha256);
    }
    // bass@s01 is still on A under the first approval: unnamed launch is stamped with it.
    auto r1 = w.launch("bass@s01");
    HL_CHECK(r1.ok() && r1->profile == kA.profile && r1->stamp && r1->stamp->approval == a1.approval);
    HL_CHECK(stampVerdict(r1->stored.record, a1, kB.profile).empty());
    // A named approval that no longer holds the task's route is refused with nothing sent.
    {
        const int a = w.provA.sends, b = w.provB.sends;
        auto stale = w.launch("bass@s03", true, a2.approval);  // a2 does not list bass@s03
        HL_CHECK(!stale.ok() && stale.error().code == "orch.launch.stale_route");
        World s;
        HL_CHECK(s.error.empty() && s.handoff(kA).ok());
        auto firstApproval = handoffApprovals(s.store, s.sid).value().front().approval;
        HL_CHECK(s.handoff(kB, {"bass@s03"}).ok());
        auto old = s.launch("bass@s03", true, firstApproval);
        HL_CHECK(!old.ok() && old.error().code == "orch.launch.stale_route" && s.provA.sends == 0 && s.provB.sends == 0);
        HL_CHECK(w.provA.sends == a && w.provB.sends == b);
    }

    // Without a handoff the record keeps its earlier shape.
    {
        World n;
        HL_CHECK(n.error.empty());
        auto r = n.launch("bass@s01");
        HL_CHECK(r.ok() && !r->stamp && r->profile == kOfflineProfile);
        std::set<std::string> keys;
        const Json rec = candidateRecordToJson(r->stored.record);
        for (const auto& [k, v] : rec["provenance"].asObject()) keys.insert(k);
        HL_CHECK((keys == std::set<std::string>{"mock", "model", "providerProfile", "role"}));
    }

    // A budget refusal raised by the role work at send time: the task fails, no retry.
    {
        World b;
        HL_CHECK(b.error.empty() && b.handoff(kB).ok());
        int calls = 0;
        auto refused = launchAssignedTask(*b.song, *b.sessions, LaunchRequest{b.sid, "bass@s01", std::nullopt, true}, b.resolver(),
                                          [&](const ws::Snapshot&, ai::ModelProvider*) -> Result<IngestResult> {
                                              ++calls;
                                              return Error{"ws.budget.exhausted", "the session budget is spent"};
                                          },
                                          b.ids);
        HL_CHECK(!refused.ok() && refused.error().code == "ws.budget.exhausted" && calls == 1);
        HL_CHECK(b.task("bass@s01").state == TaskState::Failed);
        auto retry = b.launch("bass@s01");
        HL_CHECK(!retry.ok() && retry.error().code == "orch.launch.state" && b.provB.sends == 0);
    }

    // Planted: a result without the stamp, or on the old route, fails the provenance check.
    {
        orch::CandidateRecord planted = r2->stored.record;
        planted.provenance.handoff.reset();
        HL_CHECK(!stampVerdict(planted, a2, kA.profile).empty());
        orch::CandidateRecord oldRoute = r2->stored.record;
        oldRoute.provenance.providerProfile = kA.profile;
        HL_CHECK(!stampVerdict(oldRoute, a2, kA.profile).empty());
    }
    return "";
}

}  // namespace

MG_TEST_MAIN_ARGS(handoff_launch_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    std::string err;
    if (part == "ac01") err = ac01();
    else if (part == "ac02") err = ac02();
    else err = "usage: handoff_launch_check ac01|ac02";
    if (!err.empty()) {
        std::fprintf(stderr, "handoff_launch_check %s: %s\n", part.c_str(), err.c_str());
        return 1;
    }
    std::printf("handoff_launch_check: OK %s\n", part.c_str());
    return 0;
}
