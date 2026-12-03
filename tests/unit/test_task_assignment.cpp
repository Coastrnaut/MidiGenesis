// MG-360 task assignment on the in-memory store: version 1 at session creation, attributable history, reassignment
// of role / provider profile / scope / base revision / constraints / seed without any change to the score (branch
// heads, revision count and snapshot hashes unchanged), state rules, validation and stale refusal.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

namespace {
struct Fixture {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> workspace;
    std::optional<SessionView> session;
    Fixture() {
        workspace.emplace(ws::WorkspaceService::create(store, "assignment test", ids).value());
        QVERIFY(workspace->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        DurableSessionConfig cfg;
        cfg.mode = ws::SessionMode::Collaborative;
        cfg.branch = "draft-1";
        cfg.seed = 100;
        SessionService svc(store, ids);
        session.emplace(svc.create(cfg, planSongDag({{"intro", 1, 4}, {"verse", 5, 12}, {"chorus", 13, 20}}).value(), TaskActor::user()).value());
    }
    const SessionTaskView& task(const std::string& key) const { return *session->task(key); }
    std::string headsAndCount() {
        std::string s;
        for (const auto& b : workspace->branches().value())
            s += b.name + "=" + (b.head ? b.head->str() : "-") + ";" + workspace->snapshot(b.name).value().token.str() + ";";
        auto rr = store.read();
        auto& r = rr.value();
        return s + std::to_string(r->maxSequence().value());
    }
};
const std::string kQwen = "pp_0123456789abcdef";
IntentConstraint rangeConstraint() {
    IntentConstraint c;
    c.id = "bass_range";
    c.kind = ConstraintKind::Range;
    c.value = "E1..C3";
    c.hard = true;
    return c;
}
Status moveTo(SessionService& svc, const ws::SessionId& sid, const std::string& key, std::initializer_list<std::pair<TaskState, TaskActor>> steps) {
    for (const auto& [to, actor] : steps) {
        auto v = svc.load(sid).value();
        const auto* t = v.task(key);
        auto r = svc.transition(t->record.id, t->state, t->transitionCount(), to, actor, "test");
        if (!r.ok()) return r.error();
    }
    return okStatus();
}
}  // namespace

class TestTaskAssignment : public QObject {
    Q_OBJECT
private slots:
    void profileIds() {
        QVERIFY(isValidProviderProfileId("offline"));
        QVERIFY(isValidProviderProfileId(kQwen));
        for (const char* bad : {"", "Offline", "pp_", "pp_0123456789abcde", "pp_0123456789abcdef0", "pp_0123456789ABCDEF", "pp_XYZ",
                                "sk-ant-api03-fake-0000", "pp_0123456789abcdeg"})
            QVERIFY2(!isValidProviderProfileId(bad), bad);
    }

    // US1 / SC-001: version 1 for every task, attributable.
    void initialVersion() {
        Fixture f;
        AssignmentService svc(f.store, f.ids);
        const auto head = f.workspace->snapshot("draft-1").value().revision.id;
        QCOMPARE(f.session->tasks.size(), std::size_t{16});
        for (const auto& t : f.session->tasks) {
            auto cur = svc.current(t.record.id);
            QVERIFY2(cur.ok(), cur.ok() ? "" : cur.error().message.c_str());
            const auto& a = cur.value().assignment;
            QCOMPARE(cur.value().version, 1u);
            QCOMPARE(cur.value().actor, std::string("user"));
            QCOMPARE(cur.value().reason, std::string("initial plan"));
            QCOMPARE(a.role, std::string(roleForTaskKind(t.kind)));
            QCOMPARE(a.providerProfile, std::string("offline"));
            QCOMPARE(a.scope.region, t.region);
            QVERIFY(a.scope.tracks.empty());
            QCOMPARE(a.baseRevision, head);
            QVERIFY(a.constraints.empty());
            QCOMPARE(a.seed, static_cast<std::int64_t>(100 + t.queue));
            QCOMPARE(svc.history(t.record.id).value().size(), std::size_t{1});
            QCOMPARE(t.assignmentVersion, 1u);
            QCOMPARE(t.assignment, a);
        }
    }

    // US2 / SC-002: reassign without changing music.
    void reassignWithoutScoreChange() {
        Fixture f;
        AssignmentService svc(f.store, f.ids);
        SessionService sessions(f.store, f.ids);
        const std::string before = f.headsAndCount();
        const auto sid = f.session->record.id;
        QVERIFY(moveTo(sessions, sid, "form@song", {{TaskState::Ready, TaskActor::systemActor()}}).ok());
        const auto bass = f.task("bass@s03").record.id;
        auto next = svc.current(bass).value().assignment;
        next.providerProfile = kQwen;
        next.scope = TaskScope{TaskRegion::section("chorus", 13, 16), {"Bass"}};
        next.constraints = {rangeConstraint()};
        next.seed = 7;
        auto r = svc.reassign(bass, 1, next, TaskActor::user(), "try the local model on the first half");
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(r.value().version, 2u);
        QCOMPARE(r.value().assignment, next);
        // A ready task (form) keeps its state.
        auto form = svc.current(f.task("form@song").record.id).value().assignment;
        form.seed = 99;
        QVERIFY(svc.reassign(f.task("form@song").record.id, 1, form, TaskActor::systemActor(), "new take").ok());
        auto v = sessions.load(sid).value();
        QCOMPARE(v.task("form@song")->state, TaskState::Ready);
        QCOMPARE(v.task("bass@s03")->state, TaskState::Queued);
        QCOMPARE(v.task("bass@s03")->record.providerProfile, kQwen);
        QCOMPARE(v.task("bass@s03")->record.seed, std::int64_t{7});
        QCOMPARE(v.task("bass@s03")->assignmentVersion, 2u);
        QCOMPARE(v.task("bass@s03")->assignment, next);
        // Three more reassignments (5 in total), then the score is untouched.
        for (const char* key : {"harmony@song", "motif@song", "rhythm@s01"}) {
            auto a = svc.current(f.task(key).record.id).value().assignment;
            a.seed += 1;
            QVERIFY(svc.reassign(f.task(key).record.id, 1, a, TaskActor::user(), "reseed").ok());
        }
        QCOMPARE(f.headsAndCount(), before);
        auto hist = svc.history(bass).value();
        QCOMPARE(hist.size(), std::size_t{2});
        QCOMPARE(hist[0].version, 1u);
        QCOMPARE(hist[1].actor, std::string("user"));
        QCOMPARE(hist[1].reason, std::string("try the local model on the first half"));
        // No-op stores nothing.
        auto same = svc.reassign(bass, 2, next, TaskActor::user(), "again");
        QVERIFY(same.ok());
        QCOMPARE(same.value().version, 2u);
        QCOMPARE(svc.history(bass).value().size(), std::size_t{2});
    }

    void stateRules() {
        Fixture f;
        AssignmentService svc(f.store, f.ids);
        SessionService sessions(f.store, f.ids);
        const auto sid = f.session->record.id;
        auto attempt = [&](const std::string& key) {
            auto v = sessions.load(sid).value();
            const auto* t = v.task(key);
            auto a = t->assignment;
            a.seed += 1;
            return svc.reassign(t->record.id, t->assignmentVersion, a, TaskActor::user(), "reassign");
        };
        QVERIFY(moveTo(sessions, sid, "form@song", {{TaskState::Ready, TaskActor::systemActor()}, {TaskState::Running, TaskActor::systemActor()}}).ok());
        QCOMPARE(attempt("form@song").error().code, std::string("orch.assign.state"));
        QVERIFY(moveTo(sessions, sid, "form@song", {{TaskState::WaitingApproval, TaskActor::systemActor()}}).ok());
        QCOMPARE(attempt("form@song").error().code, std::string("orch.assign.state"));
        QVERIFY(moveTo(sessions, sid, "form@song", {{TaskState::Succeeded, TaskActor::user()}}).ok());
        QCOMPARE(attempt("form@song").error().code, std::string("orch.assign.state"));
        QVERIFY(moveTo(sessions, sid, "harmony@song", {{TaskState::Ready, TaskActor::systemActor()}, {TaskState::Running, TaskActor::systemActor()},
                                                       {TaskState::Uncertain, TaskActor::systemActor()}}).ok());
        QCOMPARE(attempt("harmony@song").error().code, std::string("orch.assign.state"));
        QVERIFY(moveTo(sessions, sid, "rhythm@s01", {{TaskState::Ready, TaskActor::systemActor()}, {TaskState::Running, TaskActor::systemActor()},
                                                     {TaskState::Failed, TaskActor::systemActor()}}).ok());
        QVERIFY(attempt("rhythm@s01").ok());
        QVERIFY(moveTo(sessions, sid, "rhythm@s02", {{TaskState::Ready, TaskActor::systemActor()}, {TaskState::Running, TaskActor::systemActor()},
                                                     {TaskState::Interrupted, TaskActor::systemActor()}}).ok());
        QVERIFY(attempt("rhythm@s02").ok());
        QVERIFY(sessions.cancel(sid, TaskActor::user(), "stop").ok());
        QCOMPARE(attempt("bass@s01").error().code, std::string("orch.session.closed"));
    }

    // US3 / SC-003: every refusal stores nothing.
    void validationAndStale() {
        Fixture f;
        AssignmentService svc(f.store, f.ids);
        const auto bass = f.task("bass@s01").record.id;
        const auto base = svc.current(bass).value().assignment;
        const std::string before = svc.current(bass).value().assignment == base ? "ok" : "";
        auto expect = [&](TaskAssignment a, const char* code, const TaskActor& actor = TaskActor::user(), std::uint32_t version = 1) {
            auto r = svc.reassign(bass, version, std::move(a), actor, "test");
            QVERIFY2(!r.ok(), code);
            QCOMPARE(r.error().code, std::string(code));
            QCOMPARE(svc.history(bass).value().size(), std::size_t{1});
        };
        auto a = base;
        a.role = "drummer";
        expect(a, "orch.assign.role");
        for (const char* p : {"sk-ant-api03-fake-0000", "pp_XYZ", "pp_0123456789abcde"}) {
            a = base;
            a.providerProfile = p;
            expect(a, "orch.assign.profile");
        }
        a = base;
        a.role = "reviewer";
        a.providerProfile = kQwen;
        expect(a, "orch.assign.role_offline_only");
        a = base;
        a.scope.region = TaskRegion::section("x", 0, 4);
        expect(a, "orch.assign.scope");
        a = base;
        a.scope.region = TaskRegion::section("x", 1, kMaxPlanBar + 1);
        expect(a, "orch.assign.scope");
        a = base;
        for (std::size_t i = 0; i <= kMaxScopeTracks; ++i) a.scope.tracks.push_back("t" + std::to_string(i));
        expect(a, "orch.assign.scope");
        for (std::vector<std::string> tracks : {std::vector<std::string>{""}, std::vector<std::string>{"Bass", "Bass"},
                                                std::vector<std::string>{"a\nb"}}) {
            a = base;
            a.scope.tracks = tracks;
            expect(a, "orch.assign.scope");
        }
        a = base;
        a.constraints = {rangeConstraint(), rangeConstraint()};
        expect(a, "orch.assign.constraints");
        a = base;
        for (std::size_t i = 0; i <= kMaxTaskConstraints; ++i) {
            auto c = rangeConstraint();
            c.id = "c" + std::to_string(i);
            a.constraints.push_back(c);
        }
        expect(a, "orch.assign.constraints");
        a = base;
        a.baseRevision = ws::RevisionId(f.ids.nextUuid().value());
        expect(a, "orch.assign.base");
        // A revision on another branch: commit an edit to main, then point a draft task at it.
        {
            auto snap = f.workspace->snapshot("main").value();
            auto env = snap.envelope;
            env.score.title = "main edit";
            ws::ChangeRequest req{"main", snap.token.str(), env, ws::ChangeKind::ManualEdit, "edit", "title", {}};
            auto c = f.workspace->commit(req, ws::Actor::user());
            QVERIFY2(c.ok(), c.ok() ? "" : c.error().message.c_str());
            a = base;
            a.baseRevision = c.value().revision;
            expect(a, "orch.assign.base");
        }
        a = base;
        a.seed = 5;
        expect(a, "orch.assign.actor", TaskActor::agent("bass_specialist"));
        expect(a, "orch.assign.stale", TaskActor::user(), 2);
        // The system may not widen the planned region; the user may.
        a = base;
        a.scope.region = TaskRegion::section("wide", 1, 20);
        expect(a, "orch.assign.scope", TaskActor::systemActor());
        QVERIFY(svc.reassign(bass, 1, a, TaskActor::user(), "widen on purpose").ok());
        QCOMPARE(before, std::string("ok"));
    }

    void jsonRoundTrip() {
        TaskAssignment a;
        a.role = "bass_specialist";
        a.providerProfile = kQwen;
        a.scope = TaskScope{TaskRegion::section("verse", 5, 12), {"Bass", "Kick"}};
        a.baseRevision = ws::RevisionId(ws::processIdGenerator().nextUuid().value());
        a.constraints = {rangeConstraint()};
        a.seed = -3;
        auto back = assignmentFromJson(assignmentToJson(a));
        QVERIFY(back.ok());
        QCOMPARE(back.value(), a);
        QVERIFY(!assignmentFromJson(Json::object()).ok());
    }
};

MG_QTEST_APPLESS_MAIN(test_task_assignment, TestTaskAssignment)
#include "test_task_assignment.moc"
