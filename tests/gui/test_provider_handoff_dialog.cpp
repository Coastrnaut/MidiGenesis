// MG-461: provider handoff dialog (offscreen) over a real SQLite project file: the task table says what moves and what
// stays (a done task stays and is never sent again; a running task stays), the context preview is the structured
// workspace context (mg.role.context/1), consent is asked only when the person presses Hand off for a provider target
// (declining changes nothing), the budget line names the remaining requests, applying reassigns only the unfinished
// task, the change survives reopening in a new store instance, nothing is sent (request journal unchanged; no provider
// exists), offline needs no consent, read-only disables Hand off; names and tab order. MG-4854: a handoff that fails at any step
// changes nothing, also after reopening, and the window goes on saying why. Automated offscreen checks only.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/role_context.h"
#include "midigenesis/orchestration/session_gate.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "provider_handoff_dialog.h"

using namespace mg;
using namespace mg::ws;
using mg::gui::ProviderHandoffDialog;

namespace {

struct Project {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    bool open(const QString& path, bool create, bool readOnly = false) {
        SqliteOptions o;
        o.readOnly = readOnly;
        auto s = SqliteWorkspaceStore::open(path.toStdString(), o);
        if (!s.ok()) return false;
        store = std::move(s).take();
        auto ws = create ? WorkspaceService::create(*store, "handoff") : WorkspaceService::open(*store);
        if (!ws.ok()) return false;
        song.emplace(std::move(ws).take());
        sessions.emplace(*store);
        return true;
    }
    std::string profile(const SessionId& sid, const std::string& key) {
        return sessions->load(sid).value().task(key)->assignment.providerProfile;
    }
};

const orch::HandoffTarget kQwen{"pp_aabbccddeeff0011", "local Qwen-like test profile", "test-27b"};

int rowOf(const ProviderHandoffDialog& d, const QString& key) {
    for (int r = 0; r < d.taskRows(); ++r)
        if (d.taskText(r, 0) == key) return r;
    return -1;
}

// MG-4854: from the `nth` event on that a write transaction stores, the disk refuses.
void refuseFromEvent(SqliteWorkspaceStore& store, int nth) {
    store.setStatementHookForTest([nth, seen = 0](const StatementInfo& s) mutable -> std::optional<Error> {
        if (s.phase != StatementPhase::Before || !QString::fromStdString(s.sql).startsWith("INSERT INTO events")) return std::nullopt;
        return ++seen >= nth ? std::optional<Error>(Error{"ws.store.full", "planted: the disk is full"}) : std::nullopt;
    });
}

}  // namespace

class TestProviderHandoffDialog : public QObject {
    Q_OBJECT
private slots:
    void previewConsentApplyReopen() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        std::string bassRole;
        orch::RequestCensus census;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
            bassRole = p.sessions->load(sid).value().task("bass@s01")->record.role;
            using orch::TaskState;
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "bass@s01", TaskState::Ready, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "bass@s01", TaskState::Running, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "bass@s01", TaskState::Succeeded, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "bass@s02", TaskState::Ready, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "bass@s02", TaskState::Running, orch::TaskActor::systemActor()).ok());
            BudgetLimitValues limits;
            limits.maxRequests = 4;
            QVERIFY(ProviderBudgetLedger(*p.store).openSession("song-1", limits).ok());
            census = orch::requestCensus(*p.store).value();

            ProviderHandoffDialog d(*p.song, *p.sessions);
            d.setTargets({kQwen});
            d.setSession(sid, "song-1");
            d.selectRole(QString::fromStdString(bassRole));
            d.selectTarget(1);
            QCOMPARE(d.taskRows(), 3);
            QVERIFY(d.taskText(rowOf(d, "bass@s01"), 3).startsWith("stays: done"));
            QVERIFY(d.taskText(rowOf(d, "bass@s02"), 3).startsWith("stays: in progress"));
            QVERIFY(d.taskText(rowOf(d, "bass@s03"), 3).startsWith("moves:"));
            QVERIFY(d.contextPreview().contains(orch::kRoleContextSchema));
            QVERIFY(d.budgetText().contains("4 left"));
            auto* apply = d.findChild<QPushButton*>("handoffApply");
            QVERIFY(apply && apply->isEnabled());

            int asked = 0;
            d.setConsentCheck([&asked](const orch::HandoffTarget& t) {
                ++asked;
                return t.profile == "never";
            });
            QVERIFY(!d.handOff());
            QCOMPARE(asked, 1);
            QVERIFY(d.statusText().contains("nothing was changed"));
            QCOMPARE(p.profile(sid, "bass@s03"), std::string("offline"));
            d.setConsentCheck([&asked](const orch::HandoffTarget&) {
                ++asked;
                return true;
            });
            QVERIFY(d.handOff());
            QCOMPARE(asked, 2);
            QVERIFY(d.statusText().contains("1 task(s) now use"));
            QVERIFY(d.statusText().contains("Nothing was sent"));
            QCOMPARE(p.profile(sid, "bass@s03"), kQwen.profile);
            QCOMPARE(p.profile(sid, "bass@s01"), std::string("offline"));
            QCOMPARE(orch::requestCensus(*p.store).value(), census);
        }
        Project p2;
        QVERIFY(p2.open(path, false));
        QCOMPARE(p2.profile(sid, "bass@s03"), kQwen.profile);
        QCOMPARE(orch::requestCensus(*p2.store).value(), census);
        // Offline: no consent asked.
        ProviderHandoffDialog d(*p2.song, *p2.sessions);
        d.setTargets({kQwen});
        d.setSession(sid, "song-1");
        d.selectRole(QString::fromStdString(bassRole));
        d.selectTarget(0);
        int asked = 0;
        d.setConsentCheck([&asked](const orch::HandoffTarget&) {
            ++asked;
            return false;
        });
        QVERIFY(d.handOff());
        QCOMPARE(asked, 0);
        QCOMPARE(p2.profile(sid, "bass@s03"), std::string("offline"));
    }

    void failedHandoffChangesNothing_data() {
        QTest::addColumn<int>("event");
        QTest::newRow("first task") << 1;
        QTest::newRow("second task") << 2;
        QTest::newRow("approval record") << 4;
    }

    void failedHandoffChangesNothing() {
        QFETCH(int, event);
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        const char* keys[] = {"bass@s01", "bass@s02", "bass@s03"};
        SessionId sid;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
            BudgetLimitValues limits;
            limits.maxRequests = 4;
            QVERIFY(ProviderBudgetLedger(*p.store).openSession("song-1", limits).ok());
            ProviderHandoffDialog d(*p.song, *p.sessions);
            d.setTargets({kQwen});
            d.setConsentCheck([](const orch::HandoffTarget&) { return true; });
            d.setSession(sid, "song-1");
            d.selectRole(QString::fromStdString(p.sessions->load(sid).value().task("bass@s01")->record.role));
            d.selectTarget(1);
            QCOMPARE(d.taskRows(), 3);

            refuseFromEvent(*p.store, event);
            QVERIFY(!d.handOff());
            p.store->setStatementHookForTest({});
            QVERIFY2(d.statusText().startsWith("Nothing was handed off: "), qPrintable(d.statusText()));
            QVERIFY2(d.statusText().contains("planted: the disk is full"), qPrintable(d.statusText()));
            if (event == 2) QVERIFY2(d.statusText().contains("bass@s02"), qPrintable(d.statusText()));
            for (const char* key : keys) {
                QCOMPARE(d.taskText(rowOf(d, key), 2), QStringLiteral("offline"));
                QVERIFY(d.taskText(rowOf(d, key), 3).startsWith("moves:"));
            }
        }
        Project p2;
        QVERIFY(p2.open(path, false));
        for (const char* key : keys) QCOMPARE(p2.profile(sid, key), std::string("offline"));
        auto approvals = orch::handoffApprovals(*p2.store, sid);
        QVERIFY(approvals.ok() && approvals->empty());
    }

    void readOnlyAndNames() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
        }
        Project ro;
        QVERIFY(ro.open(path, false, true));
        ProviderHandoffDialog d(*ro.song, *ro.sessions);
        d.setReadOnly(true, "another window has this project open");
        d.setSession(sid, QString());
        QVERIFY(!d.findChild<QPushButton*>("handoffApply")->isEnabled());
        QVERIFY(d.statusText().contains("another window"));
        QVERIFY(!d.handOff());
        d.show();
        QVERIFY(QTest::qWaitForWindowExposed(&d));
        const char* names[] = {"handoffRole", "handoffTarget", "handoffTasks", "handoffContext", "handoffApply", "handoffClose"};
        for (const char* n : names) {
            auto* w = d.findChild<QWidget*>(n);
            QVERIFY2(w && !w->accessibleName().isEmpty() && !w->accessibleDescription().isEmpty(), n);
            QVERIFY2(w->focusPolicy() & Qt::TabFocus, n);
        }
    }
};

MG_QTEST_MAIN(test_provider_handoff_dialog, TestProviderHandoffDialog)
#include "test_provider_handoff_dialog.moc"
