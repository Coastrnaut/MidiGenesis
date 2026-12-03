// Request journal / provider budget ledger integration (MG-340/MG-485, migration 0006) on a real SQLite workspace file:
// the scenario of tests/core_standalone/budget_link_scenario.h with a real close-and-reopen as the restart, so the link
// column, both recoveries and the single accounted total are checked against durable state. Also checks that the
// file reaches schema version 6 with the unique link index.
#include "mg_test_main.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

#include "../core_standalone/budget_link_scenario.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

class TestBudgetLinkSqlite : public QObject {
    Q_OBJECT
private slots:
    void chargedOnceAcrossViewsAndRestarts() {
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
        const std::string failure = budget_link::run(open, restart);
        QVERIFY2(failure.empty(), failure.c_str());
        restart();
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("budget_link_probe"));
            db.setDatabaseName(QString::fromStdString(path));
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("PRAGMA user_version")) && q.next());
            QCOMPARE(q.value(0).toInt(), kSchemaVersion);
            QVERIFY(q.exec(QStringLiteral("SELECT count(*) FROM request_journal WHERE provider_attempt_id IS NOT NULL")) && q.next());
            QCOMPARE(q.value(0).toInt(), 2);
            QVERIFY(q.exec(QStringLiteral("SELECT \"unique\" FROM pragma_index_list('request_journal') WHERE name = "
                                          "'request_journal_provider_attempt'")) &&
                    q.next());
            QCOMPARE(q.value(0).toInt(), 1);
            q.finish();
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("budget_link_probe"));
    }
};

MG_QTEST_GUILESS_MAIN(test_budget_link_sqlite, TestBudgetLinkSqlite)
#include "test_budget_link_sqlite.moc"
