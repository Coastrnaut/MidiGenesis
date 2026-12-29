// MG-377..MG-381: persistent versions on real workspace files (SQLite store, mg_workspace_qt) through the workspace
// service: the storage-level head-advance guard and duplicate refusals, rollback of a dropped transaction, and the
// revision graph check after reopening the database.
#include "mg_test_main.h"
#include <algorithm>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>

#include "midigenesis/workspace/document_bridge.h"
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

    // MG-378: attribution (author type, role, operation, base/result hashes, provider labels) survives reopening.
    void metadataAfterReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        RevisionId proposal, edit;
        const ProviderRef qwen{"prof_local_qwen", "qwen/qwen3.8-27b"};
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Meta");
            QVERIFY(svc.ok());
            auto e = svc->commit(change(svc->snapshot("main").value(), scoreWith(0)), Actor::user());
            QVERIFY(e.ok());
            edit = e->revision;
            QVERIFY(svc->createBranch("ideas", BranchKind::Draft, "main", Actor::user()).ok());
            auto req = change(svc->snapshot("ideas").value(), scoreWith(4), ChangeKind::AgentPatch);
            req.provider = qwen;
            auto a = svc->commit(req, Actor::agent("melody"));
            QVERIFY(a.ok());
            proposal = a->revision;
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto m = svc->revisionMetadata(proposal.str());
        QVERIFY2(m.ok(), m.ok() ? "" : m.error().message.c_str());
        QVERIFY(m->recorded && m->authorType == ActorKind::Agent && m->role == "melody" && m->operation == "agent_patch");
        QVERIFY(m->provider && *m->provider == qwen);
        QVERIFY(m->baseRevision == edit);
        QCOMPARE(m->resultHash, svc->snapshotAt(proposal.str())->revision.envelopeHash);
        auto u = svc->revisionMetadata(edit.str());
        QVERIFY(u.ok() && u->authorType == ActorKind::User && u->operation == "manual_edit" && !u->provider);
        auto g = svc->graph();
        QVERIFY(g.ok());
        for (const auto& rec : g->records()) QVERIFY(svc->revisionMetadata(rec.id.str()).ok());
    }

    // MG-380: names persist in the database file and resolve to the content they were given to.
    void namesAfterReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        RevisionId named;
        std::string namedHash;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Names");
            QVERIFY(svc.ok());
            auto e = svc->commit(change(svc->snapshot("main").value(), scoreWith(0)), Actor::user());
            QVERIFY(e.ok());
            named = e->revision;
            namedHash = svc->snapshotAt(named.str())->revision.envelopeHash;
            QVERIFY(svc->nameVersion(named.str(), "Demo for the band", Actor::user()).ok());
            QVERIFY(svc->nameVersion(named.str(), "Old take", Actor::user()).ok());
            QVERIFY(svc->removeVersionName("old TAKE", Actor::user()).ok());
            QVERIFY(svc->commit(change(svc->snapshot("main").value(), scoreWith(5)), Actor::user()).ok());
            QCOMPARE(svc->nameVersion(named.str(), "demo for the band", Actor::user()).error().code, std::string("ws.version.exists"));
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto list = svc->namedVersions();
        QVERIFY(list.ok() && list->size() == 1);
        QCOMPARE(list->front().name, std::string("Demo for the band"));
        auto snap = svc->snapshotNamed("DEMO FOR THE BAND");
        QVERIFY(snap.ok() && snap->revision.id == named);
        QCOMPARE(snap->revision.envelopeHash, namedHash);
    }

    // MG-381: alternatives from an older version and from a named version leave every head unchanged across reopen.
    void branchFromRetainedRevision() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        RevisionId first;
        std::string mainToken;
        {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Branches");
            QVERIFY(svc.ok());
            auto a = svc->commit(change(svc->snapshot("main").value(), scoreWith(0)), Actor::user());
            QVERIFY(a.ok());
            first = a->revision;
            QVERIFY(svc->commit(change(svc->snapshot("main").value(), scoreWith(2)), Actor::user()).ok());
            QVERIFY(svc->nameVersion(first.str(), "Verse take", Actor::user()).ok());
            mainToken = svc->snapshot("main")->token.str();
            auto blobsBefore = store.value()->read().value()->blobs().stats();
            auto b1 = svc->createBranch("Older", BranchKind::Alternative, first.str(), Actor::user());
            auto b2 = svc->createBranchFromVersion("From name", BranchKind::Alternative, "verse TAKE", Actor::user());
            QVERIFY(b1.ok() && b2.ok() && b1->head == first && b2->head == first);
            auto blobsAfter = store.value()->read().value()->blobs().stats();
            QCOMPARE(blobsAfter.blobs, blobsBefore.blobs);
            QCOMPARE(svc->snapshot("main")->token.str(), mainToken);
            QCOMPARE(svc->createBranch("older", BranchKind::Draft, first.str(), Actor::user()).error().code, std::string("ws.service.name"));
        }
        auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QCOMPARE(svc->snapshot("main")->token.str(), mainToken);
        QVERIFY(svc->snapshot("Older")->revision.id == first && svc->snapshot("From name")->revision.id == first);
        QVERIFY(svc->verifyGraph(true)->ok());
    }

    // MG-379: undo/redo state survives closing and reopening the database file; each step restores exact content.
    void undoAfterReopen() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        std::vector<std::string> hashes;  // envelope hash after each edit (index 0 = initial version)
        auto withStore = [&](const std::function<void(WorkspaceService&, DocumentBridge&)>& body) {
            auto store = SqliteWorkspaceStore::open(utf8(dbPath(dir)));
            QVERIFY(store.ok());
            auto svc = hashes.empty() ? WorkspaceService::create(*store.value(), "Undo") : WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            auto b = DocumentBridge::attach(svc.value());
            QVERIFY(b.ok());
            body(svc.value(), b.value());
        };
        withStore([&](WorkspaceService& s, DocumentBridge& b) {
            hashes.push_back(s.snapshot("main")->revision.envelopeHash);
            for (int i = 0; i < 3; ++i) {
                auto score = scoreWith(std::min(i, 1));
                score.tracks[0].notes[0].locked = i == 2;  // the last edit only locks a note: Undo may take a lock back, not change what is locked (MG-4688)
                QVERIFY(b.edit(score, "edit").ok());
                hashes.push_back(b.head().revision.envelopeHash);
            }
            QVERIFY(b.undo().ok());
            QCOMPARE(b.head().revision.envelopeHash, hashes[2]);
        });
        withStore([&](WorkspaceService& s, DocumentBridge& b) {  // reopened: one undone step to redo, two to undo
            auto st = s.undoState("main");
            QVERIFY(st.ok() && st->undoDepth == 2 && st->redoDepth == 1);
            QVERIFY(b.canUndo() && b.canRedo());
            QVERIFY(b.redo().ok());
            QCOMPARE(b.head().revision.envelopeHash, hashes[3]);
            QCOMPARE(b.head().envelope.locks.notes.size(), std::size_t(1));
            QVERIFY(b.undo().ok());
            QVERIFY(b.undo().ok());
            QCOMPARE(b.head().revision.envelopeHash, hashes[1]);
        });
        withStore([&](WorkspaceService& s, DocumentBridge& b) {
            QVERIFY(b.undo().ok());
            QCOMPARE(b.head().revision.envelopeHash, hashes[0]);
            QVERIFY(!b.canUndo() && b.canRedo());
            QVERIFY(s.verifyGraph(true)->ok());
        });
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_versions, TestWorkspaceVersions)
#include "test_workspace_versions.moc"
