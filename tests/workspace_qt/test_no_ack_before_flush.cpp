// MG-2181 AC-5 on real SQLite files (test backlog.cap_0543.ac05_no_ack_before_flush). Contract:
// specs/2181-mg-2181-song-workspace-system-guard-part-1-of-2/contracts/guards.md.
// - The writable connection is the MG-337 durable class (write-ahead journal, synchronous FULL or EXTRA): the write
//   cache is never trusted without a flush.
// - Simulated power loss (process level only, no hardware cut): right after each acknowledged commit, the database file
//   and its write-ahead file are copied as they are on disk into a new folder; each copy reopens with that commit as its
//   head and a clean integrity report.
// - Failed flush: the statement hook refuses the COMMIT before it runs; the edit is not acknowledged, the save status is
//   failed and never saved, and reopening the song keeps every earlier acknowledged version as head history.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <string>
#include <vector>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

mg::Composition song(int seed) {
    mg::Composition c;
    c.title = "Flush";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + ((i + seed) % 9);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// Copies the database and its journal files exactly as they are on disk now (the connection stays open).
bool copyOnDisk(const QString& db, const QString& targetDir) {
    if (!QDir().mkpath(targetDir)) return false;
    for (const QString& suffix : {QString(), QStringLiteral("-wal")}) {
        const QString from = db + suffix;
        if (!QFile::exists(from)) continue;
        const QString to = targetDir + "/song.db" + suffix;
        if (!QFile::copy(from, to)) return false;
    }
    return true;
}
}  // namespace

class TestNoAckBeforeFlush : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;

private slots:
    void acknowledgedCommitsSurviveCopies();
};

void TestNoAckBeforeFlush::acknowledgedCommitsSurviveCopies() {
    QVERIFY(dir_.isValid());
    QVERIFY(QDir(dir_.path()).mkpath("song"));
    const QString db = dir_.filePath("song/song.db");
    SaveTracker tracker;
    std::vector<std::string> acknowledged;
    {
        auto store = SqliteWorkspaceStore::open(u8(db));
        QVERIFY(store.ok());
        // The write cache is never trusted without a flush.
        QVERIFY(store.value()->durability().cls == DurabilityClass::Durable);
        auto diag = store.value()->diagnostics();
        QVERIFY(diag.ok() && diag->synchronous >= 2 && diag->journalMode == "wal");

        auto svc = WorkspaceService::create(*store.value(), "Flush song");
        QVERIFY(svc.ok());
        auto person = DocumentBridge::attach(svc.value());
        QVERIFY(person.ok());
        for (int i = 1; i <= 3; ++i) {
            tracker.markPending();
            tracker.beginSave();
            auto r = person->edit(song(i), "v" + std::to_string(i));
            tracker.finish(r);
            QVERIFY(r.ok());
            QVERIFY(tracker.view().state == SaveState::Saved);
            acknowledged.push_back(r->revision.str());
            // Power loss right after the acknowledgement: the files on disk at this moment.
            const QString copyDir = dir_.filePath(QStringLiteral("copy%1").arg(i));
            QVERIFY(copyOnDisk(db, copyDir));
            auto copy = SqliteWorkspaceStore::open(u8(copyDir + "/song.db"));
            QVERIFY2(copy.ok(), copy.ok() ? "" : copy.error().message.c_str());
            auto reopened = WorkspaceService::open(*copy.value());
            QVERIFY(reopened.ok());
            auto head = reopened->snapshot("main");
            QVERIFY(head.ok());
            QCOMPARE(QString::fromStdString(head->revision.id.str()), QString::fromStdString(acknowledged.back()));
            auto problems = copy.value()->integrityProblems();
            QVERIFY(problems.ok() && problems->empty());
        }

        // Failed flush: COMMIT refused before it runs.
        bool refused = false;
        store.value()->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
            if (i.sql == "COMMIT" && i.phase == StatementPhase::Before) {
                refused = true;
                return mg::Error{"ws.store.io", "injected flush failure (MG-2181)"};
            }
            return std::nullopt;
        });
        tracker.markPending();
        tracker.beginSave();
        auto failed = person->edit(song(9), "never acknowledged");
        tracker.finish(failed);
        store.value()->setStatementHookForTest({});
        QVERIFY(refused);
        QVERIFY(!failed.ok());
        QVERIFY(tracker.view().state == SaveState::Failed);
        QCOMPARE(tracker.view().commits, std::uint64_t{3});

    }  // the song is closed here

    // Reopen the song itself: every acknowledged version is there and the head is the last acknowledged one.
    auto again = SqliteWorkspaceStore::open(u8(db));
    QVERIFY(again.ok());
    auto svc2 = WorkspaceService::open(*again.value());
    QVERIFY(svc2.ok());
    auto hist = svc2->history("main", 100);
    QVERIFY(hist.ok());
    for (const auto& id : acknowledged) {
        bool found = false;
        for (const auto& h : hist.value()) found = found || h.record.id.str() == id;
        QVERIFY(found);
    }
    QCOMPARE(QString::fromStdString(svc2->snapshot("main")->revision.id.str()), QString::fromStdString(acknowledged.back()));
    auto problems = again.value()->integrityProblems();
    QVERIFY(problems.ok() && problems->empty());
}

MG_QTEST_MAIN(test_no_ack_before_flush, TestNoAckBeforeFlush)
#include "test_no_ack_before_flush.moc"
