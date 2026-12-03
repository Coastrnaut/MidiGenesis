// MG-324: single writer queue over the SQLite store (mg_workspace_qt). The writer thread opens the write connection;
// each reader thread opens its own connection; concurrent clients commit with stale retry; the persisted history is a
// gap-free ordered chain after reopening; and the writer's store refuses use from any other thread.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <thread>
#include <vector>

#include "midigenesis/workspace/writer_queue.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
mg::Composition scoreWith(int client, int i) {
    mg::Composition c;
    c.title = "Writer sqlite";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    mg::Note n;
    n.id = c.allocateId();
    n.start = i * 10;
    n.duration = 120;
    n.pitch = 36 + (client * 13 + i) % 80;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

StoreFactory sqliteFactory(const std::string& path) {
    return [path]() -> mg::Result<std::shared_ptr<WorkspaceStore>> {
        auto s = SqliteWorkspaceStore::open(path);
        if (!s.ok()) return s.error();
        return std::shared_ptr<WorkspaceStore>(std::move(s).take());
    };
}
}  // namespace

class TestWorkspaceWriter : public QObject {
    Q_OBJECT
private slots:
    void concurrentReadersAndWritersOnSqlite() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            QVERIFY(WorkspaceService::create(*store.value(), "writer").ok());
        }
        auto q = WriterQueue::start(sqliteFactory(path));
        QVERIFY2(q.ok(), q.ok() ? "" : q.error().message.c_str());
        WriterQueue& queue = *q.value();
        constexpr int kClients = 3, kPerClient = 15, kReaders = 3;
        std::atomic<int> committed{0}, otherErrors{0}, readerProblems{0}, readerSnapshots{0};
        std::atomic<bool> done{false};
        std::vector<std::thread> threads;
        for (int c = 0; c < kClients; ++c)
            threads.emplace_back([&, c] {
                for (int i = 0; i < kPerClient; ++i)
                    for (;;) {
                        auto snap = queue.snapshot("main").get();
                        if (!snap.ok()) { ++otherErrors; return; }
                        ChangeRequest r;
                        r.branch = "main";
                        r.baseToken = snap->token.str();
                        r.proposed = envelopeFromScore(scoreWith(c, i)).value();
                        r.reason = "client";
                        auto res = queue.commit(r, Actor::user()).get();
                        if (res.ok()) { ++committed; break; }
                        if (res.error().code != "ws.service.stale") { ++otherErrors; return; }
                    }
            });
        for (int rdr = 0; rdr < kReaders; ++rdr)
            threads.emplace_back([&] {
                auto reader = openReader(sqliteFactory(path));  // own connection on this thread
                if (!reader.ok()) { ++readerProblems; return; }
                std::uint64_t last = 0;
                while (!done) {
                    auto s = reader->service.snapshot("main");
                    if (!s.ok()) {
                        if (s.error().code != "ws.store.busy") ++readerProblems;
                        continue;
                    }
                    if (s->token.sequence < last || envelopeHash(s->envelope) != s->token.contentHash) ++readerProblems;
                    last = s->token.sequence;
                    ++readerSnapshots;
                }
            });
        for (int c = 0; c < kClients; ++c) threads[static_cast<std::size_t>(c)].join();
        done = true;
        for (std::size_t i = kClients; i < threads.size(); ++i) threads[i].join();
        QCOMPARE(otherErrors.load(), 0);
        QCOMPARE(readerProblems.load(), 0);
        QCOMPARE(committed.load(), kClients * kPerClient);
        QVERIFY(readerSnapshots.load() > 0);
        qInfo() << "sqlite writer:" << committed.load() << "commits," << readerSnapshots.load() << "reader snapshots";
        queue.stop();
        // Reopen: the persisted chain is complete and ordered.
        auto reader = openReader(sqliteFactory(path));
        QVERIFY(reader.ok());
        auto hist = reader->service.history("main", 1000).value();
        QCOMPARE(hist.size(), static_cast<std::size_t>(kClients * kPerClient + 1));
        for (std::size_t i = 0; i < hist.size(); ++i) {
            QCOMPARE(hist[i].record.sequence, static_cast<std::uint64_t>(hist.size() - i));
            if (i + 1 < hist.size()) QCOMPARE(hist[i].record.parents.front(), hist[i + 1].record.id);
        }
    }

    // MG-326: read models are published by the writer thread after the SQLite commit; a held model never changes.
    void readModelsPublishedAfterCommitOnSqlite() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(WorkspaceService::create(*store.value(), "published").ok());
        }
        ReadModelPublisher pub;
        auto queue = WriterQueue::start(sqliteFactory(path)).take();
        queue->setPublisher(&pub);
        auto head = queue->snapshot("main").get().value();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.token.str();
        r.proposed = envelopeFromScore(scoreWith(1, 1)).value();
        r.reason = "first";
        auto c1 = queue->commit(r, Actor::user()).get();
        QVERIFY(c1.ok());
        ReadModelPtr first = pub.current("main");
        QVERIFY(first && first->token == c1->token);
        const std::string firstScore = mg::toJson(first->envelope.score).dump();
        const RenderTicket ticket = pub.beginRender(first);
        r.baseToken = c1->token.str();
        r.proposed = envelopeFromScore(scoreWith(2, 2)).value();
        auto c2 = queue->commit(r, Actor::user()).get();
        QVERIFY(c2.ok());
        QCOMPARE(mg::toJson(first->envelope.score).dump(), firstScore);  // held model unchanged
        QVERIFY(!pub.isCurrent(ticket));                                  // stale render discarded
        QCOMPARE(pub.current("main")->token, c2->token);
        queue->setPublisher(nullptr);
    }

    void writerStoreIsThreadOwned() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        {
            auto store = SqliteWorkspaceStore::open(path);
            QVERIFY(WorkspaceService::create(*store.value(), "affinity").ok());
        }
        auto queue = WriterQueue::start(sqliteFactory(path)).take();
        // Leak the writer's store pointer out of a job and use it from this (non-writer) thread: refused.
        auto leaked = queue->submit<WorkspaceStore*>([](WorkspaceService& s) -> mg::Result<WorkspaceStore*> { return &s.store(); }).get();
        QVERIFY(leaked.ok());
        auto r = leaked.value()->read();
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("ws.store.thread"));
        // Inside a job (on the writer thread) the same store works.
        auto inJob = queue->submit<bool>([](WorkspaceService& s) -> mg::Result<bool> { return s.store().read().ok(); }).get();
        QVERIFY(inJob.ok() && inJob.value());
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_writer, TestWorkspaceWriter)
#include "test_workspace_writer.moc"
