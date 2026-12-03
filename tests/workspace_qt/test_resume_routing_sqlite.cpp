// MG-494 resume/retry routing on a real SQLite workspace file: the scenarios of
// tests/core_standalone/resume_routing_scenario.h with a real close-and-reopen as the restart. An interrupted durable
// tool loop resumes from its last durable record at every interruption point without repeating a paid call (scripted
// mock provider, no network); linked reservations stay charged once across the journal and ledger views after reopen.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

#include "../core_standalone/resume_routing_scenario.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
struct FileStore {
    std::string path;
    std::unique_ptr<WorkspaceStore> store;
    WorkspaceStore& open() {
        if (!store) {
            auto s = SqliteWorkspaceStore::open(path);
            if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
            store = std::move(s).take();
        }
        return *store;
    }
    void restart() { store.reset(); }
};
}  // namespace

class TestResumeRoutingSqlite : public QObject {
    Q_OBJECT
private slots:
    void toolLoopResumesAfterReopenAtEveryPoint() {
        QTemporaryDir dir;
        FileStore f{dir.filePath(QStringLiteral("loop.sqlite")).toUtf8().toStdString(), nullptr};
        const std::string failure = resume_routing::toolLoopMatrix([&]() -> WorkspaceStore& { return f.open(); }, [&] { f.restart(); });
        QVERIFY2(failure.empty(), failure.c_str());
    }
    void toolLoopFailureOutcomesSurviveReopen() {
        QTemporaryDir dir;
        FileStore f{dir.filePath(QStringLiteral("fail.sqlite")).toUtf8().toStdString(), nullptr};
        const std::string failure = resume_routing::toolLoopFailures([&]() -> WorkspaceStore& { return f.open(); }, [&] { f.restart(); });
        QVERIFY2(failure.empty(), failure.c_str());
    }
    void linkedChargeSurvivesReopen() {
        QTemporaryDir dir;
        FileStore f{dir.filePath(QStringLiteral("charge.sqlite")).toUtf8().toStdString(), nullptr};
        const std::string failure = resume_routing::linkedCharge([&]() -> WorkspaceStore& { return f.open(); }, [&] { f.restart(); });
        QVERIFY2(failure.empty(), failure.c_str());
    }
    void retryChainAndRenewalOnFile() {
        QTemporaryDir dir;
        FileStore f{dir.filePath(QStringLiteral("retry.sqlite")).toUtf8().toStdString(), nullptr};
        std::string failure = resume_routing::retryChainLinked([&]() -> WorkspaceStore& { return f.open(); });
        QVERIFY2(failure.empty(), failure.c_str());
        FileStore g{dir.filePath(QStringLiteral("renew.sqlite")).toUtf8().toStdString(), nullptr};
        failure = resume_routing::budgetRenewal([&]() -> WorkspaceStore& { return g.open(); });
        QVERIFY2(failure.empty(), failure.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_resume_routing_sqlite, TestResumeRoutingSqlite)
#include "test_resume_routing_sqlite.moc"
