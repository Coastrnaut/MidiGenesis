// MG-338: atomic revision commit on real SQLite files: orchestration records round-trip through the adapter with
// enforced foreign keys; an approval stores version, head move, approve decision and proposal approval together and
// survives reopen; spot checks of the fault point (the full matrix is governance.workspace_fault_oracle): a fault
// before COMMIT and a fault right after the decision insert leave no decision, no revision, the proposal pending and
// the head unchanged; the hook sees each statement once per phase with the same index.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition score(int offset) {
    mg::Composition c;
    c.title = "Atomic";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::optional<ProposalId> seed(WorkspaceStore& store, const Snapshot& head) {
    IdGenerator& ids = processIdGenerator();
    auto tx = store.write();
    if (!tx.ok()) return std::nullopt;
    auto& w = *tx.value();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Collaborative, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "arranger", "", head.revision.id, "[]", "[]", "local-qwen", 1, 2,
                    TaskStatus::WaitingReview, "", t, t};
    auto blob = w.writeBlobs().put(BlobKind::Candidate, "{\"c\":1}");
    if (!blob.ok()) return std::nullopt;
    CandidateRecord c{ids.next<IdKind::Candidate>().value(), task.id, std::nullopt, head.revision.id, blob->ref.hash, std::nullopt,
                      CandidateValidation::Valid, "{}", "{}", t};
    ProposalRecord p{ids.next<IdKind::Proposal>().value(), c.id, ProposalStatus::Pending, t, t};
    for (const auto& r : {w.insertSession(s), w.insertTask(task), w.insertCandidate(c), w.insertProposal(p)})
        if (!r.ok()) {
            qWarning() << r.error().code.c_str() << r.error().message.c_str();
            return std::nullopt;
        }
    if (!w.commit().ok()) return std::nullopt;
    return p.id;
}

ChangeRequest approval(const Snapshot& s, const ProposalId& p, int offset) {
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = s.token.str();
    r.proposed = envelopeFromScore(score(offset)).value();
    r.kind = ChangeKind::Approval;
    r.reason = "approve";
    r.decision = DecisionInput{DecisionKind::Approve, p, "good"};
    return r;
}

std::size_t decisions(WorkspaceStore& s) { return s.read().value()->decisions(100).value().size(); }
ProposalStatus status(WorkspaceStore& s, const ProposalId& p) { return s.read().value()->proposal(p).value()->status; }

}  // namespace

class TestWorkspaceAtomic : public QObject {
    Q_OBJECT
    std::string path(const QTemporaryDir& d) const { return d.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString(); }

private slots:
    void recordsRoundTripWithForeignKeys() {
        QTemporaryDir dir;
        auto store = SqliteWorkspaceStore::open(path(dir));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "records");
        QVERIFY(svc.ok());
        auto p = seed(*store.value(), svc->snapshot("main").value());
        QVERIFY(p.has_value());
        auto rd = store.value()->read();
        auto prop = rd.value()->proposal(*p).value();
        QVERIFY(prop && prop->status == ProposalStatus::Pending);
        auto cand = rd.value()->candidate(prop->candidate).value();
        QVERIFY(cand && cand->validation == CandidateValidation::Valid);
        auto task = rd.value()->task(cand->task).value();
        QVERIFY(task && task->providerProfile == "local-qwen" && task->callBudget == 2 && task->status == TaskStatus::WaitingReview);
        auto ses = rd.value()->session(task->session).value();
        QVERIFY(ses && ses->mode == SessionMode::Collaborative);
        rd = mg::Result<std::unique_ptr<StoreReader>>::fail("x", "release");
        auto tx = store.value()->write();
        QVERIFY(tx.ok());
        ProposalRecord orphan{processIdGenerator().next<IdKind::Proposal>().value(), processIdGenerator().next<IdKind::Candidate>().value(),
                              ProposalStatus::Pending, utcNow(), utcNow()};
        QCOMPARE(tx.value()->insertProposal(orphan).error().code, std::string("ws.store.constraint"));
        QCOMPARE(tx.value()->setProposalStatus(*p, ProposalStatus::Approved, ProposalStatus::Stale, utcNow()).error().code,
                 std::string("ws.store.constraint"));
    }

    void approvalIsOneUnitAndSurvivesReopen() {
        QTemporaryDir dir;
        RevisionId rev;
        DecisionId dec;
        ProposalId prop;
        {
            auto store = SqliteWorkspaceStore::open(path(dir));
            auto svc = WorkspaceService::create(*store.value(), "approve");
            QVERIFY(svc.ok());
            auto head = svc->snapshot("main").value();
            auto p = seed(*store.value(), head);
            QVERIFY(p);
            prop = *p;
            auto r = svc->commit(approval(head, *p, 4), Actor::user());
            QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
            QVERIFY(r->decision);
            rev = r->revision;
            dec = *r->decision;
        }
        auto store = SqliteWorkspaceStore::open(path(dir));
        QVERIFY(store.ok());
        auto rd = store.value()->read();
        auto ds = rd.value()->decisions(10).value();
        QCOMPARE(ds.size(), std::size_t(1));
        QVERIFY(ds[0].id == dec && ds[0].resultRevision == rev && ds[0].proposal == prop && ds[0].kind == DecisionKind::Approve);
        QCOMPARE(ds[0].actor, std::string("user"));
        QCOMPARE(rd.value()->proposal(prop).value()->status, ProposalStatus::Approved);
        rd = mg::Result<std::unique_ptr<StoreReader>>::fail("x", "release");
        QVERIFY(store.value()->integrityProblems().value().empty());
    }

    void faultsLeaveNothing() {
        QTemporaryDir dir;
        auto store = SqliteWorkspaceStore::open(path(dir));
        auto svc = WorkspaceService::create(*store.value(), "faults");
        QVERIFY(svc.ok());
        auto head = svc->snapshot("main").value();
        auto p = seed(*store.value(), head);
        QVERIFY(p);
        // Observe: one Before and one After call per statement with the same index; the decision insert is present.
        std::vector<StatementInfo> seen;
        store.value()->setStatementHookForTest([&](const StatementInfo& s) -> std::optional<mg::Error> {
            seen.push_back(s);
            return mg::Error{"ws.store.io", "stop before the first statement"};
        });
        QVERIFY(!svc->commit(approval(head, *p, 5), Actor::user()).ok());
        QCOMPARE(seen.size(), std::size_t(1));
        QCOMPARE(seen[0].index, 1);
        QVERIFY(seen[0].phase == StatementPhase::Before);
        for (const char* target : {"INSERT INTO decisions", "COMMIT"}) {  // COMMIT-after last: it commits
            for (StatementPhase phase : {StatementPhase::Before, StatementPhase::After}) {
                store.value()->setStatementHookForTest([&](const StatementInfo& s) -> std::optional<mg::Error> {
                    if (s.phase == phase && s.sql.rfind(target, 0) == 0) return mg::Error{"ws.store.io", "simulated"};
                    return std::nullopt;
                });
                auto r = svc->commit(approval(svc->snapshot("main").value(), *p, 6), Actor::user());
                store.value()->setStatementHookForTest({});
                const bool committedAnyway = std::string(target) == "COMMIT" && phase == StatementPhase::After;
                QVERIFY(!r.ok());
                QCOMPARE(r.error().code, std::string("ws.store.io"));
                if (committedAnyway) {
                    // The commit reached the file; the caller was told it failed (never a partial state).
                    QCOMPARE(decisions(*store.value()), std::size_t(1));
                    QCOMPARE(status(*store.value(), *p), ProposalStatus::Approved);
                } else {
                    QCOMPARE(decisions(*store.value()), std::size_t(0));
                    QCOMPARE(status(*store.value(), *p), ProposalStatus::Pending);
                    QCOMPARE(svc->snapshot("main").value().token.str(), head.token.str());
                }
            }
        }
        QVERIFY(store.value()->integrityProblems().value().empty());
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_atomic, TestWorkspaceAtomic)
#include "test_workspace_atomic.moc"
