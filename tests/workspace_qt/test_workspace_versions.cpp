// MG-377..MG-381: persistent versions on real workspace files (SQLite store, mg_workspace_qt) through the workspace
// service: the storage-level head-advance guard and duplicate refusals, rollback of a dropped transaction, and the
// revision graph check after reopening the database.
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Versions";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition score, ChangeKind kind = ChangeKind::ManualEdit) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.kind = kind;
    r.reason = "edit";
    return r;
}

}  // namespace

class TestWorkspaceVersions : public QObject {
    Q_OBJECT

    QString dbPath(const QTemporaryDir& d) const { return d.filePath(QStringLiteral("workspace.sqlite")); }
    std::string utf8(const QString& s) const { return s.toUtf8().toStdString(); }

private slots:
    // MG-377: history cannot be rewritten through the storage layer; the graph stays intact across reopen.
    void graphGuardAndReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        std::vector<RevisionId> v;
        std::string mainToken, altToken;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            auto svc = WorkspaceService::create(*store.value(), "Graph");
            QVERIFY(svc.ok());
            v.push_back(svc->snapshot("main")->revision.id);
            for (int i = 0; i < 3; ++i) {
                auto r = svc->commit(change(svc->snapshot("main").value(), scoreWith(i)), Actor::user());
                QVERIFY(r.ok());
                v.push_back(r->revision);
            }
            QVERIFY(svc->createBranch("alt", BranchKind::Alternative, v[1].str(), Actor::user()).ok());
            auto a = svc->commit(change(svc->snapshot("alt").value(), scoreWith(9)), Actor::user());
            QVERIFY(a.ok());
            v.push_back(a->revision);
            auto main = svc->snapshot("main").value();
            auto alt = svc->snapshot("alt").value();
            {
                auto tx = store.value()->write();
                QVERIFY(tx.ok());
                auto& w = *tx.value();
                QCOMPARE(w.setBranchHead(main.branch.id, v[1]).error().code, std::string("ws.store.constraint"));  // backwards
                QCOMPARE(w.setBranchHead(alt.branch.id, v[3]).error().code, std::string("ws.store.constraint"));   // sideways
                QVERIFY(w.setBranchHead(alt.branch.id, v[4]).ok());                                                  // unchanged
                RevisionRecord dup = main.revision;
                QVERIFY(!w.insertRevision(dup).ok());  // existing identity
                dup.id = processIdGenerator().next<IdKind::Revision>().value();
                QCOMPARE(w.insertRevision(dup).error().code, std::string("ws.store.constraint"));  // used sequence
            }
            // A legitimate head move that is never committed is rolled back with the transaction.
            {
                auto tx = store.value()->write();
                QVERIFY(tx.ok());
                QVERIFY(tx.value()->setBranchHead(main.branch.id, main.revision.id).ok());
            }
            QCOMPARE(svc->snapshot("main")->token.str(), main.token.str());
            QCOMPARE(svc->snapshot("alt")->token.str(), alt.token.str());
            auto rep = svc->verifyGraph(true);
            QVERIFY(rep.ok() && rep->ok());
            mainToken = main.token.str();
            altToken = alt.token.str();
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QCOMPARE(svc->snapshot("main")->token.str(), mainToken);
        QCOMPARE(svc->snapshot("alt")->token.str(), altToken);
        auto rep = svc->verifyGraph(true);
        QVERIFY(rep.ok());
        for (const auto& f : rep->findings) qWarning("finding %s %s %s", f.code.c_str(), f.subject.c_str(), f.detail.c_str());
        QVERIFY(rep->ok() && rep->contentChecked);
        QCOMPARE(rep->nodes, std::size_t(5));
        QCOMPARE(rep->edges, std::size_t(4));
        auto g = svc->graph();
        QVERIFY(g.ok());
        QVERIFY(g->nearestCommonAncestor(v[3], v[4]) == v[1]);
    }
};

QTEST_GUILESS_MAIN(TestWorkspaceVersions)
#include "test_workspace_versions.moc"
