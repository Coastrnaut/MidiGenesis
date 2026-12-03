// MG-376 session integration gate on a real SQLite workspace file: the shared scenario
// (tests/core_standalone/session_gate_scenario.h) for the guided, collaborative and autonomous modes with a real close
// and reopen as every restart (no shutdown step), plus a read-only second instance whose recovery is computed but not
// stored. No provider object is constructed; nothing is sent.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

#include "../core_standalone/session_gate_scenario.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;

class TestSessionGateSqlite : public QObject {
    Q_OBJECT
private:
    void runMode(ws::SessionMode mode) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        std::unique_ptr<ws::WorkspaceStore> store;
        auto open = [&]() -> ws::WorkspaceStore& {
            if (!store) {
                auto s = ws::SqliteWorkspaceStore::open(path);
                if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
                store = std::move(s).take();
            }
            return *store;
        };
        auto restart = [&] { store.reset(); };
        const std::string failure = session_gate::run(mode, open, restart);
        QVERIFY2(failure.empty(), failure.c_str());
        restart();
        // A read-only second instance: the session reads back, recovery is reported but nothing is stored.
        ws::SqliteOptions ro;
        ro.readOnly = true;
        auto reader = ws::SqliteWorkspaceStore::open(path, ro);
        QVERIFY(reader.ok());
        orch::SessionService sessions(*reader.value());
        auto list = sessions.list();
        QVERIFY(list.ok() && list.value().size() == 1);
        auto rec = sessions.recoverAfterRestart(list.value().front().id);
        QVERIFY(rec.ok() && !rec.value().stored && rec.value().moved.empty());
    }
private slots:
    void guided() { runMode(ws::SessionMode::Guided); }
    void collaborative() { runMode(ws::SessionMode::Collaborative); }
    void autonomous() { runMode(ws::SessionMode::Autonomous); }
};

MG_QTEST_GUILESS_MAIN(test_session_gate_sqlite, TestSessionGateSqlite)
#include "test_session_gate_sqlite.moc"
