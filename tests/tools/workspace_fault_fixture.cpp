// MG-338: fault-matrix fixture for the independent atomicity oracle (tests/scripts/test_workspace_fault_oracle.py).
// Usage: workspace_fault_fixture <directory>
// Every workspace below is built identically (deterministic id generator and service clock): create, one manual edit,
// then a session, task, candidate and pending proposal written through the storage port. The measured operation is
// ONE approval commit: an envelope with an attached MGL plan (score, plan, constraints, locks, envelope blobs), the
// revision and its parent, the branch head move, an approve decision, the proposal approval and the commit event.
//   baseline/  setup only (the "before" state)
//   clean/     setup + approval with an observing hook (the "after" state; records the statement list)
//   k<N>-before/, k<N>-after/  setup + approval with statement N failing before / after it executed (test hook)
// With MG_FAULT_COLD=1 every run has a process of its own, so each approval reads the private marks from the stored songs
// (MG-4303); without it one uncounted approval comes first and every run knows them already.
// Prints one JSON line: statements, sql[], baseline, clean, runs[{k, phase, path, ok, error}]. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

const char* kPlan = "MGL 1\nCOMPOSITION \"Fault matrix\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G | F | C }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

constexpr std::int64_t kEpochMs = 1764460800000;  // 2025-11-30T00:00:00Z, fixed so every run is identical

struct Deterministic {
    std::int64_t clockMs = kEpochMs;
    std::uint64_t lcg = 0x9E3779B97F4A7C15ull;
    IdGenerator ids{[this] { return clockMs += 1; },
                    [this](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(lcg >> 56);
                        }
                        return true;
                    }};
    WorkspaceService::Clock clock() {
        return [] { return UtcTime{kEpochMs + 1000000}; };
    }
};

mg::Composition editScore() {
    mg::Composition c;
    c.title = "Fault matrix";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 96;
        n.duration = 96;
        n.pitch = 64 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Prepared {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> service;
    ProposalId proposal;
};

mg::Result<Prepared> prepare(const std::string& path, Deterministic& det) {
    auto st = SqliteWorkspaceStore::open(path);
    if (!st.ok()) return st.error();
    Prepared p;
    p.store = std::move(st).take();
    auto svc = WorkspaceService::create(*p.store, "Fault matrix", det.ids, det.clock());
    if (!svc.ok()) return svc.error();
    p.service.emplace(std::move(svc).take());
    auto head = p.service->snapshot("main");
    if (!head.ok()) return head.error();
    ChangeRequest edit;
    edit.branch = "main";
    edit.baseToken = head->token.str();
    edit.proposed = envelopeFromScore(editScore()).value();
    edit.reason = "edit";
    auto e = p.service->commit(edit, Actor::user());
    if (!e.ok()) return e.error();
    auto tx = p.store->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    const UtcTime t{kEpochMs + 2000000};
    const WorkspaceSessionRecord s{det.ids.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt, "{}",
                          SessionStatus::Active, t, t};
    const TaskRecord task{det.ids.next<IdKind::Task>().value(), s.id, "composer", "whole song", e->revision, "[]", "[\"score\"]", "native",
                          3, 1, TaskStatus::WaitingReview, "", t, t};
    auto blob = w.writeBlobs().put(BlobKind::Candidate, "{\"plan\":\"fault matrix\"}");
    if (!blob.ok()) return blob.error();
    const CandidateRecord c{det.ids.next<IdKind::Candidate>().value(), task.id, std::nullopt, e->revision, blob->ref.hash, std::nullopt,
                            CandidateValidation::Valid, "{}", "{\"provider\":\"native\"}", t};
    const ProposalRecord prop{det.ids.next<IdKind::Proposal>().value(), c.id, ProposalStatus::Pending, t, t};
    for (const auto& r : {w.insertSession(s), w.insertTask(task), w.insertCandidate(c), w.insertProposal(prop)})
        if (!r.ok()) return r.error();
    if (auto r = w.commit(); !r.ok()) return r.error();
    p.proposal = prop.id;
    return p;
}

mg::Result<CommitResult> approve(Prepared& p) {
    auto head = p.service->snapshot("main");
    if (!head.ok()) return head.error();
    auto loaded = mg::orch::wb::loadPlan(kPlan, 3);
    if (!loaded.ok()) return mg::Error{"fixture.plan", "the fixture plan does not compile"};
    auto ps = mg::orch::wb::planState(*loaded.composition);
    auto env = envelopeFromProject(*ps.project);
    if (!env.ok()) return env.error();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    r.proposed = std::move(env).take();
    r.kind = ChangeKind::Approval;
    r.reason = "approve composer proposal";
    r.decision = DecisionInput{DecisionKind::Approve, p.proposal, "approved after audition"};
    return p.service->commit(r, Actor::user());
}

std::string freshDir(const QString& root, const QString& name) {
    QDir d(root);
    d.mkpath(name);
    const QString path = d.filePath(name + QStringLiteral("/workspace.sqlite"));
    for (const char* suffix : {"", "-wal", "-shm", "-journal"}) QFile::remove(path + QString::fromLatin1(suffix));
    return path.toUtf8().toStdString();
}

// One approval with statement k failing before or after it ran.
mg::Result<mg::Json> faultRun(const QString& root, int k, StatementPhase phase) {
    const bool before = phase == StatementPhase::Before;
    Deterministic det;
    const std::string path = freshDir(root, QStringLiteral("k%1-%2").arg(k).arg(before ? QStringLiteral("before") : QStringLiteral("after")));
    auto p = prepare(path, det);
    if (!p.ok()) return p.error();
    p->store->setStatementHookForTest([k, phase](const StatementInfo& s) -> std::optional<mg::Error> {
        if (s.index == k && s.phase == phase) return mg::Error{"ws.store.io", "simulated I/O fault (MG-338 fault matrix)"};
        return std::nullopt;
    });
    auto r = approve(p.value());
    p->store->setStatementHookForTest({});
    mg::Json run = mg::Json::object();
    run["k"] = k;
    run["phase"] = before ? "before" : "after";
    run["path"] = path;
    run["ok"] = r.ok();
    run["error"] = r.ok() ? std::string() : r.error().code;
    return run;
}

// The same run in a process of its own.
mg::Result<mg::Json> coldRun(const QString& root, int k, StatementPhase phase) {
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MG_FAULT_ONE"), QString::number(phase == StatementPhase::Before ? k : -k));
    child.setProcessEnvironment(env);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("workspace_fault_fixture"), root});
    if (!child.waitForFinished(60000) || child.exitCode() != 0) return mg::Error{"fixture.child", child.readAllStandardError().toStdString()};
    return mg::Json::parse(child.readAllStandardOutput().toStdString());
}

int fail(const mg::Error& e) {
    std::fprintf(stderr, "workspace_fault_fixture: %s: %s\n", e.code.c_str(), e.message.c_str());
    return 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_fault_fixture, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2) {
        std::fprintf(stderr, "usage: workspace_fault_fixture <directory>\n");
        return 2;
    }
    const QString root = QString::fromLocal8Bit(argv[1]);
    QDir().mkpath(root);
    if (const int one = qEnvironmentVariableIntValue("MG_FAULT_ONE"); one != 0) {
        auto run = faultRun(root, one < 0 ? -one : one, one < 0 ? StatementPhase::After : StatementPhase::Before);
        if (!run.ok()) return fail(run.error());
        std::printf("%s\n", run->dump().c_str());
        return 0;
    }
    const bool cold = qEnvironmentVariableIntValue("MG_FAULT_COLD") == 1;
    mg::Json out = mg::Json::object();

    {  // baseline: the state before the approval
        Deterministic det;
        const std::string path = freshDir(root, QStringLiteral("baseline"));
        auto p = prepare(path, det);
        if (!p.ok()) return fail(p.error());
        out["baseline"] = path;
    }
    if (!cold) {  // a first approval, not counted: the process then knows the private marks of these scores and reads them only
                  // once (MG-4303), so every following run has the same statements
        Deterministic det;
        auto p = prepare(freshDir(root, QStringLiteral("first")), det);
        if (!p.ok()) return fail(p.error());
        if (auto r = approve(p.value()); !r.ok()) return fail(r.error());
    }
    std::vector<std::string> sql;
    {  // clean run with an observing hook
        Deterministic det;
        const std::string path = freshDir(root, QStringLiteral("clean"));
        auto p = prepare(path, det);
        if (!p.ok()) return fail(p.error());
        p->store->setStatementHookForTest([&sql](const StatementInfo& s) -> std::optional<mg::Error> {
            if (s.phase == StatementPhase::Before) sql.push_back(s.sql);
            return std::nullopt;
        });
        auto r = approve(p.value());
        if (!r.ok()) return fail(r.error());
        p->store->setStatementHookForTest({});
        out["clean"] = path;
    }
    mg::Json sqlJson = mg::Json::array();
    for (const auto& s : sql) sqlJson.push(mg::Json(s));
    out["statements"] = static_cast<std::int64_t>(sql.size());
    out["sql"] = std::move(sqlJson);
    mg::Json runs = mg::Json::array();
    for (int k = 1; k <= static_cast<int>(sql.size()); ++k) {
        for (StatementPhase phase : {StatementPhase::Before, StatementPhase::After}) {
            auto run = cold ? coldRun(root, k, phase) : faultRun(root, k, phase);
            if (!run.ok()) return fail(run.error());
            runs.push(std::move(run).take());
        }
    }
    out["runs"] = std::move(runs);
    std::printf("%s\n", out.dump().c_str());
    return 0;
}
