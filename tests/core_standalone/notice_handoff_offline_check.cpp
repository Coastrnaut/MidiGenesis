// MG-1289 (backlog.cap_0003.ac01): a guided three-task session on a provider profile; the first role finishes, the
// middle role fails at its provider. The failure notice (MG-462 offers) names the failed task and its session; the
// handoff it opens (handoffScopeForOffer -> MG-461 preview/apply) with Offline moves exactly the unfinished task ids,
// asks no consent and sends nothing; a scripted runner then starts each unfinished task on its assigned route: the
// finished role receives no dispatch, no provider receives one and the song finishes (3 of 3 tasks succeeded).
// Planted: the same run without the handoff dispatches to the provider (the runner's count is real). Memory store and
// scripted fixtures only: no provider exists here.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>

#include "midigenesis/orchestration/offline_fallback.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/session_gate.h"
#include "midigenesis/workspace/provider_budget.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

const HandoffTarget kProvider{"pp_00112233aabbccdd", "Claude-like test profile", "test-model"};
const char* kKeys[] = {"harmony", "motif", "bass"};  // queue order; motif is the middle role

TaskGraph threeTasks() {
    TaskGraph g;
    auto add = [&](const char* key, TaskKind kind, std::vector<std::string> pre) {
        PlannedTask t;
        t.key = key;
        t.kind = kind;
        t.region = TaskRegion::wholeSong();
        t.role = std::string(roleForTaskKind(kind));
        t.prerequisites = std::move(pre);
        auto s = g.addTask(t);
        if (!s.ok()) std::printf("addTask %s: %s\n", key, s.error().code.c_str());
    };
    add("harmony", TaskKind::Harmony, {});
    add("motif", TaskKind::Motif, {"harmony"});
    add("bass", TaskKind::Bass, {"harmony"});
    return g;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    SessionId sid;
    bool ok = false;
    World() {
        song.emplace(WorkspaceService::create(store, "notice-handoff", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) return;
        sessions.emplace(store, ids, mgtest::StepClock{});
        DurableSessionConfig cfg;
        cfg.mode = SessionMode::Guided;
        cfg.branch = "main";
        cfg.brief = "A short pop song in E minor.";
        auto v = sessions->create(cfg, threeTasks(), TaskActor::user());
        if (!v.ok()) {
            std::printf("create: %s\n", v.error().code.c_str());
            return;
        }
        sid = v.value().record.id;
        ok = v.value().tasks.size() == 3;
    }
    SessionTaskView task(const std::string& key) { return *sessions->load(sid).value().task(key); }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a);
    }
    // Every task on the provider (the person's consented choice), then: harmony done, motif failed at the provider.
    bool startOnProviderAndFailMiddle() {
        BudgetLimitValues limits;
        limits.maxRequests = 6;
        if (!ProviderBudgetLedger(store, ids).openSession("song-1", limits).ok()) return false;
        auto on = applyHandoff(*song, *sessions, HandoffScope{sid, "", {}}, kProvider, "song-1", true, TaskActor::user(), ids);
        if (!on.ok() || on->switched.size() != 3) return false;
        return move("harmony", TaskState::Ready).ok() && move("harmony", TaskState::Running).ok() &&
               move("harmony", TaskState::WaitingApproval).ok() && move("harmony", TaskState::Succeeded, TaskActor::user()).ok() &&
               move("motif", TaskState::Ready).ok() && move("motif", TaskState::Running).ok() && move("motif", TaskState::Failed).ok();
    }
};

// The scripted session runner: starts every task that is not finished on its assigned route, in queue order. Offline
// work is scripted (native algorithms stand-in) and completes through the guided review; a provider route is counted
// and does not complete (no provider exists here).
struct RunLog {
    std::map<std::string, int> startsByRole;
    int providerStarts = 0;
    int offlineStarts = 0;
};
RunLog runSession(World& w) {
    RunLog log;
    for (const char* key : kKeys) {
        auto t = w.task(key);
        if (t.state == TaskState::Succeeded) continue;
        if (t.state == TaskState::Failed && !w.move(key, TaskState::Queued, TaskActor::user()).ok()) continue;  // the person's retry
        ++log.startsByRole[t.record.role];
        if (t.assignment.providerProfile != kOfflineProfile) {
            ++log.providerStarts;
            continue;
        }
        ++log.offlineStarts;
        if (w.task(key).state == TaskState::Queued) w.move(key, TaskState::Ready);
        w.move(key, TaskState::Running);
        w.move(key, TaskState::WaitingApproval);
        w.move(key, TaskState::Succeeded, TaskActor::user());
    }
    return log;
}

void acceptanceFlow() {
    World w;
    EXPECT(w.ok);
    if (!w.ok) return;
    EXPECT(w.startOnProviderAndFailMiddle());
    const std::string finishedRole = w.task("harmony").record.role;
    const TaskId motif = w.task("motif").record.id, bass = w.task("bass").record.id, harmony = w.task("harmony").record.id;

    // The notice: the failed middle task, with its session.
    auto offers = offlineFallbackOffers(w.store);
    EXPECT(offers.ok());
    if (!offers.ok()) return;
    const OfflineFallbackOffer* notice = nullptr;
    for (const auto& o : offers.value())
        if (o.task && *o.task == motif) notice = &o;
    EXPECT(notice != nullptr);
    if (!notice) return;
    EXPECT(notice->session && *notice->session == w.sid);
    EXPECT(notice->failure.find("the task failed at its provider") != std::string::npos);

    // Open the handoff from the notice: session, every role; choose Offline.
    auto scope = handoffScopeForOffer(*notice);
    EXPECT(scope && scope->session == w.sid && scope->role.empty() && scope->keys.empty());
    if (!scope) return;
    const auto census = requestCensus(w.store).value();
    auto preview = previewHandoff(*w.song, *w.sessions, *scope, HandoffTarget{}, "");
    EXPECT(preview.ok());
    if (!preview.ok()) return;
    EXPECT(!preview->consentRequired && preview->budget.sufficient && preview->switching == 2);
    for (const auto& t : preview->tasks) {
        if (t.task == harmony) EXPECT(t.action == HandoffAction::KeepDone);
        if (t.task == motif || t.task == bass) EXPECT(t.action == HandoffAction::Switch);
    }
    auto applied = applyHandoff(*w.song, *w.sessions, *scope, HandoffTarget{}, "", false, TaskActor::user(), w.ids);
    EXPECT(applied.ok());
    if (!applied.ok()) return;
    std::set<std::string> moved;
    for (const auto& a : applied->switched) moved.insert(a.task.str());
    EXPECT((moved == std::set<std::string>{motif.str(), bass.str()}));  // exactly the unfinished task ids
    EXPECT(w.task("harmony").assignment.providerProfile == kProvider.profile);  // the finished task keeps its route
    EXPECT(w.task("harmony").state == TaskState::Succeeded);
    EXPECT(w.task("motif").assignment.providerProfile == kOfflineProfile && w.task("bass").assignment.providerProfile == kOfflineProfile);
    EXPECT(requestCensus(w.store).value() == census);  // nothing sent

    // The session runs on: offline only, never the finished role, and the song finishes.
    const auto log = runSession(w);
    EXPECT(log.startsByRole.count(finishedRole) == 0);
    EXPECT(log.providerStarts == 0);
    EXPECT(log.offlineStarts == 2);
    for (const char* key : kKeys) EXPECT(w.task(key).state == TaskState::Succeeded);
    EXPECT(requestCensus(w.store).value() == census);
}

void plantedWithoutHandoff() {
    // The service works but the handoff is never reached: the run dispatches to the failing provider again.
    World w;
    EXPECT(w.ok && w.startOnProviderAndFailMiddle());
    const auto log = runSession(w);
    EXPECT(log.providerStarts == 2);  // the acceptance's "no provider dispatch" would fail
    EXPECT(w.task("bass").state != TaskState::Succeeded);
}

void offerWithoutSession() {
    OfflineFallbackOffer pauseOnly;
    pauseOnly.key = "pause-only";
    EXPECT(!handoffScopeForOffer(pauseOnly));
}
}  // namespace

MG_TEST_MAIN(notice_handoff_offline_check) {
    acceptanceFlow();
    plantedWithoutHandoff();
    offerWithoutSession();
    if (g_fail) return 1;
    std::printf("notice_handoff_offline_check: OK\n");
    return 0;
}
