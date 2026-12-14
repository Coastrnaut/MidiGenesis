// MG-361 role context (Qt-free contract in mg_core): exact scope (notes equal an independent filter), locks and
// references kept, budget refusal instead of truncation, determinism, minimization (no title, no path-like text), base
// revision binding, task constraints, tool names from the per-role table, and the task.context record (metadata only).
// Also the core rules of the per-role tool-set table. No provider is involved.
#include "mg_test_main.h"
#include <QtTest>

#include <set>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_context.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

namespace {
constexpr Tick kBar = 1920;  // 4/4 at 480 ppq

Composition song(const std::string& bassName = "Bass", bool withLock = true) {
    Composition c;
    c.title = "D:\\songs\\private demo";  // must never reach a context
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = std::string(name) == "Bass" ? bassName : name;
        t.role = std::string(name) == "Bass" ? TrackRole::Bass : TrackRole::Lead;
        for (int bar = 1; bar <= 16; ++bar)
            for (int beat = 0; beat < 2; ++beat) {
                Note n;
                n.id = c.allocateId();
                n.start = (bar - 1) * kBar + beat * 960;
                n.duration = 480;
                n.pitch = (t.role == TrackRole::Bass ? 36 : 64) + (bar % 5);
                n.velocity = 80;
                n.locked = withLock && (t.role == TrackRole::Bass && bar == 14 && beat == 0);  // a lock outside the scope
                t.notes.push_back(n);
            }
        c.tracks.push_back(t);
    }
    MotifDef m;
    m.id = "hook";
    m.degrees = {0, 2, 4};
    m.durations = {480, 480, 960};
    c.motifs.push_back(m);
    return c;
}

struct Fixture {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> workspace;
    std::optional<SessionView> session;
    explicit Fixture(const std::string& bassName = "Bass") {
        workspace.emplace(ws::WorkspaceService::create(store, "context test", ids).value());
        auto snap = workspace->snapshot("main").value();
        auto env = ws::envelopeFromScore(song(bassName, false)).value();
        ws::ChangeRequest req{"main", snap.token.str(), env, ws::ChangeKind::ManualEdit, "fixture", "song", {}};
        auto committed = workspace->commit(req, ws::Actor::user());
        if (!committed.ok()) qFatal("fixture commit failed: %s", committed.error().message.c_str());
        // Then lock one bass note outside the task scope (a lock change of its own).
        auto locked = ws::envelopeFromScore(song(bassName, true)).value();
        ws::ChangeRequest lock{"main", committed.value().token.str(), locked, ws::ChangeKind::LockChange, "lock", "bar 14", {}};
        auto lockCommit = workspace->commit(lock, ws::Actor::user());
        if (!lockCommit.ok()) qFatal("fixture lock failed: %s", lockCommit.error().message.c_str());
        SessionService sessions(store, ids);
        DurableSessionConfig cfg;
        cfg.branch = "main";
        cfg.mode = ws::SessionMode::Guided;
        session.emplace(sessions.create(cfg, planSongDag({{"verse", 5, 12}}).value(), TaskActor::user()).value());
        // Narrow the bass task to the Bass track with one task constraint.
        AssignmentService assign(store, ids);
        const auto* bass = session->task("bass@s01");
        auto next = bass->assignment;
        next.scope.tracks = {bassName};
        IntentConstraint c;
        c.id = "bass_range";
        c.kind = ConstraintKind::Range;
        c.value = "E1..C3";
        next.constraints = {c};
        if (!assign.reassign(bass->record.id, 1, next, TaskActor::user(), "narrow").ok()) qFatal("reassign failed");
        session.emplace(sessions.load(session->record.id).value());
    }
    const SessionTaskView& bass() const { return *session->task("bass@s01"); }
};
}  // namespace

class TestRoleContext : public QObject {
    Q_OBJECT
private slots:
    void exactScopeAndReferences() {
        Fixture f;
        auto ctx = buildTaskContextFor(*f.workspace, f.bass());
        QVERIFY2(ctx.ok(), ctx.ok() ? "" : ctx.error().message.c_str());
        const Json& j = ctx.value().context;
        QCOMPARE(j["schema"].asString(), std::string(kRoleContextSchema));
        QCOMPARE(j["task"]["key"].asString(), std::string("bass@s01"));
        QCOMPARE(j["task"]["role"].asString(), std::string("bass_specialist"));
        // Independent filter: Bass notes whose start lies in bars 5..12.
        const auto head = f.workspace->snapshot("main").value();
        std::set<std::int64_t> expected;
        for (const auto& t : head.envelope.score.tracks)
            if (t.name == "Bass")
                for (const auto& n : t.notes) {
                    const int bar = static_cast<int>(n.start / kBar) + 1;
                    if (bar >= 5 && bar <= 12) expected.insert(static_cast<std::int64_t>(n.id));
                }
        std::set<std::int64_t> got;
        for (const auto& n : j["notes"]["notes"].asArray()) {
            QCOMPARE(n["track"].asString(), std::string("Bass"));
            got.insert(n["id"].asInt());
        }
        QCOMPARE(got, expected);
        QCOMPARE(got.size(), std::size_t{16});
        // Locks kept even outside the scope; references are stable.
        bool lockFound = false;
        for (const auto& t : head.envelope.score.tracks)
            for (const auto& n : t.notes)
                if (n.locked)
                    for (const auto& l : j["summary"]["locks"]["notes"].asArray())
                        if (l.asInt() == static_cast<std::int64_t>(n.id)) lockFound = true;
        QVERIFY(lockFound);
        QCOMPARE(j["base"]["revision"].asString(), f.bass().assignment.baseRevision.str());
        QCOMPARE(j["base"]["token"].asString(), head.token.str());
        QCOMPARE(ctx.value().baseToken, head.token.str());
        QCOMPARE(j["task_constraints"].asArray().size(), std::size_t{1});
        QCOMPARE(j["score_motifs"].asArray().size(), std::size_t{1});
        QCOMPARE(j["scope"]["tracks"].asArray().size(), std::size_t{1});
        // Tools come from the per-role table.
        QCOMPARE(ctx.value().tools, roleToolNames("bass_specialist"));
        QCOMPARE(ctx.value().toolSetVersion, kRoleToolSetVersion);
        // Minimized: no title, bounded, deterministic.
        QVERIFY(ctx.value().text.find("private demo") == std::string::npos);
        QVERIFY(ctx.value().text.find("D:\\") == std::string::npos);
        QVERIFY(ctx.value().bytes <= TaskContextOptions{}.maxBytes);
        QCOMPARE(ctx.value().estimatedTokens, ctx.value().bytes / 4);
        auto again = buildTaskContextFor(*f.workspace, f.bass());
        QCOMPARE(again.value().text, ctx.value().text);
        QCOMPARE(again.value().hash, ctx.value().hash);
        QCOMPARE(ctx.value().hash.size(), std::size_t{64});
    }

    void refusals() {
        Fixture f;
        TaskContextOptions tiny;
        tiny.maxBytes = 1024;
        auto small = buildTaskContextFor(*f.workspace, f.bass(), tiny);
        QVERIFY(!small.ok());
        QCOMPARE(small.error().code, std::string("orch.ctx.budget_too_small"));
        TaskContextOptions bad;
        bad.maxBytes = 100;
        QCOMPARE(buildTaskContextFor(*f.workspace, f.bass(), bad).error().code, std::string("orch.ctx.bad_options"));
        // A snapshot that is not the task's base revision.
        auto snap = f.workspace->snapshot("main").value();
        auto env = snap.envelope;
        env.score.title = "next";
        ws::ChangeRequest req{"main", snap.token.str(), env, ws::ChangeKind::ManualEdit, "edit", "title", {}};
        QVERIFY(f.workspace->commit(req, ws::Actor::user()).ok());
        auto newer = f.workspace->snapshot("main").value();
        QCOMPARE(buildTaskContext(newer, f.bass()).error().code, std::string("orch.ctx.base"));
        // A scope track that does not exist.
        auto task = f.bass();
        task.assignment.scope.tracks = {"Nonexistent"};
        QCOMPARE(buildTaskContextFor(*f.workspace, task).error().code, std::string("orch.ctx.scope"));
    }

    // MG-3551 FR-003 and FR-007: a path-like track name from a file is cleaned where it enters the task (the path is
    // replaced, the track keeps its number), so the context is built and still holds no path-like text (MG-179 / MG-488).
    void minimizationRefusesPathLikeScope() {
        Fixture f("D:\\bass");
        auto ctx = buildTaskContextFor(*f.workspace, f.bass());
        QVERIFY2(ctx.ok(), ctx.ok() ? "" : ctx.error().message.c_str());
        QVERIFY(ctx.value().text.find("D:\\") == std::string::npos);
        ai::StructuredRequest probe;
        probe.turns = {{"user", ctx.value().text, {}, {}}};
        ProviderBudget budget;
        budget.maxPromptBytes = ctx.value().text.size() + 1;
        QVERIFY(!promptMinimizationViolation(probe, budget));
    }

    void recordIsMetadataOnly() {
        Fixture f;
        auto ctx = buildTaskContextFor(*f.workspace, f.bass()).value();
        QVERIFY(recordTaskContext(f.store, f.ids, f.bass().record.id, ctx, ws::utcNow()).ok());
        auto r = f.store.read();
        auto events = r.value()->eventsFor(f.bass().record.id.str()).value();
        const ws::EventRecord* rec = nullptr;
        for (const auto& e : events)
            if (e.kind == "task.context") rec = &e;
        QVERIFY(rec != nullptr);
        auto p = Json::parse(rec->payload).value();
        QCOMPARE(p["hash"].asString(), ctx.hash);
        QCOMPARE(p["bytes"].asInt(), static_cast<std::int64_t>(ctx.bytes));
        QCOMPARE(p["estimatedTokens"].asInt(), static_cast<std::int64_t>(ctx.estimatedTokens));
        QCOMPARE(p["baseRevision"].asString(), ctx.baseRevision.str());
        QCOMPARE(p["toolSetVersion"].asInt(), static_cast<std::int64_t>(kRoleToolSetVersion));
        QCOMPARE(p["tools"].asArray().size(), ctx.tools.size());
        QVERIFY(rec->payload.find("\"notes\"") == std::string::npos);
        QVERIFY(rec->payload.find("Bass") == std::string::npos);
        QVERIFY(rec->payload.size() < 2048);
        // The session still loads with the extra event.
        SessionService sessions(f.store, f.ids);
        QVERIFY(sessions.load(f.session->record.id).ok());
    }

    void toolSetTableRules() {
        static_assert(kMaxRoleTools == 16);  // MG-611 (v2)
        const auto& sets = roleToolSets();
        QCOMPARE(sets.size(), builtinRoleProfiles().size());
        QVERIFY(roleToolSetProblems(sets).empty());
        for (const auto& p : builtinRoleProfiles()) {
            const RoleToolSet* s = roleToolSet(p.id);
            QVERIFY2(s != nullptr, p.id.c_str());
            QVERIFY(s->tools.size() <= kMaxRoleTools);
            if (!p.mayUseProvider) QVERIFY2(s->tools.empty(), p.id.c_str());
            for (const auto& e : s->tools)
                if (e.cls == ToolClass::Propose) QVERIFY2(p.proposesChanges, p.id.c_str());
        }
        QVERIFY(roleToolSet("reviewer")->tools.empty());
        QVERIFY(roleToolSet("coordinator")->tools.empty());
        QVERIFY(roleToolSet("revision_specialist")->tools.empty());
        QVERIFY(!roleToolSet("dj"));
        // Injected violations are reported.
        auto broken = sets;
        broken[0].tools.push_back(broken[0].tools.front());                       // duplicate
        for (auto& s : broken)
            if (s.role == "reviewer") s.tools.push_back({"song.read", ToolClass::Read, {}});         // offline-only role
            else if (s.role == "independent_critic") s.tools.push_back({"song.propose", ToolClass::Propose, {}});  // non-proposer
        broken.push_back({"dj", {}});                                             // unknown role
        QVERIFY(roleToolSetProblems(broken).size() >= 4);
        auto big = sets;
        for (int i = 0; i < 13; ++i) big[1].tools.push_back({"guide.read" + std::to_string(i), ToolClass::Analyze, {}});
        QVERIFY(!roleToolSetProblems(big).empty());
        // JSON export.
        const Json j = roleToolSetsToJson();
        QCOMPARE(j["schema"].asString(), std::string(kRoleToolsSchema));
        QCOMPARE(j["version"].asInt(), std::int64_t{kRoleToolSetVersion});
        QCOMPARE(j["roles"].asArray().size(), sets.size());
    }
};

MG_QTEST_APPLESS_MAIN(test_role_context, TestRoleContext)
#include "test_role_context.moc"
