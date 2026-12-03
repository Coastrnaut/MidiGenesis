// MG-478 task queue controls panel (offscreen): spoken names; rows read as text (position, task, state in words, what
// it waits for); Move earlier with Ctrl+Up reorders durably (a new panel over the same store shows the order); Skip of a
// hard prerequisite is refused with the dependents named in the preview; Skip of the review with Alt+K is stored;
// retrying an uncertain task needs the acknowledgement check box; a stale panel is refused and re-reads.
#include "mg_test_main.h"
#include <QApplication>
#include <QCheckBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTreeWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "queue_controls_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestQueueControlsPanel : public QObject {
    Q_OBJECT
private slots:
    void controlsByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "queue", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();

        QueueControlsPanel panel(store, sessions, sid);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.rowTexts().size(), 16);
        QVERIFY(panel.rowTexts().front().startsWith("1. form@song"));
        QVERIFY(panel.rowTexts().front().contains("queued"));

        // Move bass@s03 earlier with Ctrl+Up.
        QVERIFY(panel.selectTask("bass@s03"));
        auto* list = panel.findChild<QTreeWidget*>("queueControlsList");
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Up, Qt::ControlModifier);
        QVERIFY2(panel.statusText().contains("Moved"), qPrintable(panel.statusText()));
        const auto keys = panel.keysInOrder();
        QVERIFY(keys.indexOf("bass@s03") + 1 == keys.indexOf("bass@s02"));
        QCOMPARE(panel.selectedKey(), QString("bass@s03"));

        // Skip of a hard prerequisite: button disabled, preview names the dependents; the action refuses.
        QVERIFY(panel.selectTask("harmony@song"));
        QVERIFY(!panel.findChild<QPushButton*>("queueControlsSkip")->isEnabled());
        QVERIFY(panel.previewText().contains("bass@s01") && panel.previewText().contains("review@song"));
        QVERIFY(!panel.skipSelected());

        // Skip the review with a reason, Alt+K.
        QVERIFY(panel.selectTask("review@song"));
        panel.findChild<QLineEdit*>("queueControlsReason")->setText("later");
        list->setFocus();
        QTest::keyClick(list, Qt::Key_K, Qt::AltModifier);
        QVERIFY2(panel.statusText().contains("Skipped"), qPrintable(panel.statusText()));
        QVERIFY(panel.rowTexts().last().contains("cancelled"));

        // Uncertain retry needs the acknowledgement.
        QVERIFY(mgtest::moveTask(sessions, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "form@song", TaskState::Running, TaskActor::systemActor()).ok());
        {
            const auto v = sessions.load(sid).take();
            QVERIFY(sessions.markDispatchIntent(v.task("form@song")->record.id, v.task("form@song")->transitionCount()).ok());
        }
        QVERIFY(sessions.recoverAfterRestart(sid).ok());
        // The panel still shows the old queue: an action is refused as stale and the panel re-reads.
        QVERIFY(panel.selectTask("bass@s01"));
        QVERIFY(!panel.moveLater());
        QVERIFY(panel.statusText().contains("changed"));
        QVERIFY(panel.selectTask("form@song"));
        auto* retry = panel.findChild<QPushButton*>("queueControlsRetry");
        QVERIFY(retry->isEnabled());
        QVERIFY(!panel.retrySelected());
        QVERIFY(panel.statusText().contains("charged"));
        auto* ack = panel.findChild<QCheckBox*>("queueControlsAcknowledge");
        ack->setFocus();
        QTest::keyClick(ack, Qt::Key_Space);
        QVERIFY(ack->isChecked());
        list->setFocus();
        QTest::keyClick(list, Qt::Key_R, Qt::AltModifier);
        QVERIFY2(panel.statusText().contains("Retried"), qPrintable(panel.statusText()));
        QVERIFY(!ack->isChecked());  // the acknowledgement is never kept for the next retry

        // A new panel over the same store shows the stored order and states.
        QueueControlsPanel again(store, sessions, sid);
        QCOMPARE(again.keysInOrder(), panel.keysInOrder());
        QCOMPARE(again.rowTexts(), panel.rowTexts());
    }
};

MG_QTEST_MAIN(test_queue_controls_panel, TestQueueControlsPanel)
#include "test_queue_controls_panel.moc"
