// MG-468 role task cards panel (offscreen): legacy mode says cards exist only for workspace sessions; on a real SQLite
// song workspace one card per stored task, generated from the records (a provider reassignment and a cancellation show
// on their cards), the role filter shows one role's cards, sessions can be switched, keyboard moves the card and Enter
// reports the task id, every control is named, nothing has a percent sign and reading writes nothing.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "role_task_cards_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
QString digest(ws::WorkspaceService& svc) {
    auto r = svc.store().read().value();
    QString d = QString::number(r->maxSequence().value());
    auto sessions = r->sessions().value();
    for (const auto& s : sessions) {
        auto tasks = r->tasks(s.id).value();
        for (const auto& t : tasks) d += QString::fromStdString(t.id.str()) + QString::number(t.updatedAt.ms);
    }
    return d + QString::number(r->events(100000).value().size());
}
}  // namespace

class TestRoleTaskCardsPanel : public QObject {
    Q_OBJECT
private slots:
    void legacyNote() {
        StudioDocument doc;
        RoleTaskCardsPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.cardCount(), 0);
        QVERIFY(panel.statusText().contains("only for sessions of a song workspace"));
        QVERIFY(namingDefects(&panel).isEmpty());
    }

    // MG-2523 AC-1: the screen names the provider; a profile set up later shows at the next refresh.
    void cardsNameTheConfiguredProvider() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        auto* svc = doc.workspaceService();
        orch::SessionService sessions(svc->store());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto made = sessions.create(cfg, orch::planSongDag({{"verse", 1, 8}}).value(), orch::TaskActor::user());
        QVERIFY(made.ok());
        const auto profile = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "test-model", {}, "My bass writer").value();
        orch::AssignmentService assign(svc->store());
        const auto task = made.value().task("harmony@song")->record.id;
        auto next = assign.current(task).value().assignment;
        next.providerProfile = profile.id;
        QVERIFY(assign.reassign(task, 1, next, orch::TaskActor::user(), "provider").ok());

        RoleTaskCardsPanel panel(&doc);
        auto harmony = [&] {
            for (int i = 0; i < panel.cardCount(); ++i)
                if (panel.cardText(i).contains("harmony@song")) return panel.cardText(i);
            return QString();
        };
        const QString before = harmony();  // the MG-468 card, without a source
        QVERIFY(before.contains("provider profile " + QString::fromStdString(profile.id)) && !before.contains("My bass writer"));
        ai::ProviderProfileRegistry configured;
        panel.setProfileSource([&configured] { return configured; });
        QVERIFY(harmony().contains("is not configured on this computer"));
        QVERIFY(configured.add(profile).ok());
        panel.refresh();
        QVERIFY(harmony().contains("My bass writer") && harmony().contains("test-model") && harmony().contains(QString::fromStdString(profile.id)));
    }

    void cardsFromStoredRecords() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        auto* svc = doc.workspaceService();
        orch::SessionService sessions(svc->store());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto first = sessions.create(cfg, orch::planSongDag({{"verse", 1, 8}}).value(), orch::TaskActor::user());
        QVERIFY(first.ok());
        const auto harmony = first.value().task("harmony@song")->record.id;
        {
            orch::AssignmentService assign(svc->store());
            auto cur = assign.current(harmony).value();
            auto next = cur.assignment;
            next.providerProfile = "pp_00000000000000aa";
            QVERIFY(assign.reassign(harmony, 1, next, orch::TaskActor::user(), "provider").ok());
        }
        QVERIFY(sessions.transition(first.value().task("bass@s01")->record.id, orch::TaskState::Queued, 0, orch::TaskState::Cancelled,
                                    orch::TaskActor::user(), "not needed")
                    .ok());

        RoleTaskCardsPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.sessionCount(), 1);
        QCOMPARE(panel.cardCount(), static_cast<int>(first.value().tasks.size()));
        int harmonyRow = -1, bassRow = -1;
        for (int i = 0; i < panel.cardCount(); ++i) {
            QVERIFY(!orch::containsPercentOrEstimate(panel.cardText(i).toStdString()));
            if (panel.cardText(i).contains("harmony@song")) harmonyRow = i;
            if (panel.cardText(i).contains("bass@s01")) bassRow = i;
        }
        QVERIFY(harmonyRow >= 0 && bassRow >= 0);
        QVERIFY(panel.cardText(harmonyRow).contains("provider profile pp_00000000000000aa"));
        QVERIFY(panel.cardText(harmonyRow).contains("assignment version 2"));
        QVERIFY(panel.cardText(harmonyRow).contains("model not recorded"));
        QVERIFY(panel.cardText(bassRow).contains("cancelled") && panel.cardText(bassRow).contains("not needed"));
        QVERIFY(panel.cardText(bassRow).contains("verse, bars 1-8"));
        // Colour follows the state's token (light theme); colours may repeat, the symbol and word never do.
        QCOMPARE(panel.cardColor(bassRow), QColor(QString::fromStdString(*orch::vizThemeColor("light", orch::vizCue("cancelled").colorToken))));
        QVERIFY(panel.cardText(bassRow).startsWith(QString::fromUtf8(orch::vizCue("cancelled").symbol.data())));
        QVERIFY(panel.cardText(harmonyRow).startsWith(QString::fromUtf8(orch::vizCue("queued").symbol.data())));

        // Role filter.
        panel.setRoleFilter("harmony_specialist");
        QCOMPARE(panel.cardCount(), 1);
        QVERIFY(panel.cardText(0).contains("harmony@song"));
        panel.setRoleFilter(QString());
        QCOMPARE(panel.cardCount(), static_cast<int>(first.value().tasks.size()));

        // Keyboard: Down then Enter reports the task id of the current card.
        QSignalSpy activated(&panel, &RoleTaskCardsPanel::cardActivated);
        auto* list = panel.findChild<QWidget*>("taskCardsList");
        QVERIFY(list);
        panel.selectCard(0);
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Down);
        QTest::keyClick(list, Qt::Key_Return);
        QCOMPARE(activated.count(), 1);
        QCOMPARE(activated.at(0).at(0).toString(), QString::fromStdString(panel.cards().cards[1].task.str()));

        // A second session: newest first after Refresh only when nothing was chosen; switch explicitly.
        const QString before = digest(*svc);
        auto second = sessions.create(cfg, orch::planSongDag({{"a", 1, 4}, {"b", 5, 8}}).value(), orch::TaskActor::user());
        QVERIFY(second.ok());
        const QString after = digest(*svc);
        panel.refresh();
        QCOMPARE(panel.sessionCount(), 2);
        QVERIFY(panel.cards().session == first.value().record.id);  // the chosen session is kept
        QVERIFY(panel.selectSession(0));
        QVERIFY(panel.cards().session == second.value().record.id);
        QCOMPARE(panel.cardCount(), static_cast<int>(second.value().tasks.size()));
        QCOMPARE(digest(*svc), after);
        QVERIFY(before != after);
        QVERIFY(namingDefects(&panel).isEmpty());
    }
};

MG_QTEST_MAIN(test_role_task_cards_panel, TestRoleTaskCardsPanel)
#include "test_role_task_cards_panel.moc"
