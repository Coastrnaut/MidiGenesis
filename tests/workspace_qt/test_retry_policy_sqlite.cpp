// Retry policy (MG-372) on a real SQLite workspace file: the scenario of tests/core_standalone/retry_policy_scenario.h
// with a real close-and-reopen as the restart, so attempt chains, attempt numbers, states, pending decisions and the
// journal budget totals are compared against durable state. Mock providers only.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

#include "../core_standalone/retry_policy_scenario.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

class TestRetryPolicySqlite : public QObject {
    Q_OBJECT
private slots:
    void persistedAccountingAcrossRestart() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        std::unique_ptr<WorkspaceStore> store;
        auto open = [&]() -> WorkspaceStore& {
            if (!store) {
                auto s = SqliteWorkspaceStore::open(path);
                if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
                store = std::move(s).take();
            }
            return *store;
        };
        auto restart = [&] { store.reset(); };
        const std::string failure = retry_scenario::run(open, restart);
        QVERIFY2(failure.empty(), failure.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_retry_policy_sqlite, TestRetryPolicySqlite)
#include "test_retry_policy_sqlite.moc"
