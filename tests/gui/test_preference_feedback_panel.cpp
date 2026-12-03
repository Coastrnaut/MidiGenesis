// MG-504 preference feedback panel (offscreen): spoken names; choosing by keyboard records a local choice with its
// reason; the same candidate twice is refused; the summary says it is a stated preference, not quality; a declined reset
// changes nothing; a confirmed reset retires the choices while every candidate stays; no provider attempt.
#include "mg_test_main.h"
#include <QLineEdit>
#include <QPushButton>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "preference_feedback_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestPreferenceFeedbackPanel : public QObject {
    Q_OBJECT
private slots:
    void chooseAndReset() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "prefer", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();

        PreferenceFeedbackPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setTaskOf(QString::fromStdString(c1.recordHash)));
        QCOMPARE(panel.candidateCount(), 2);
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* reason = panel.findChild<QLineEdit*>("preferenceReason");
        reason->setFocus();
        QTest::keyClicks(reason, "warmer");
        auto* first = panel.findChild<QPushButton*>("preferenceChooseFirst");
        first->setFocus();
        QTest::keyClick(first, Qt::Key_Space);
        QVERIFY2(panel.statusText().startsWith("Recorded"), qPrintable(panel.statusText()));
        QCOMPARE(panel.choiceLines().size(), 1);
        QVERIFY(panel.choiceLines().front().contains("Preferred candidate 1 over candidate 2"));
        QVERIFY(panel.choiceLines().front().contains("warmer"));
        QVERIFY(panel.summaryText().contains("not a measure of quality"));

        panel.setPair(0, 0);
        QVERIFY(!panel.choose(PreferenceChoice::First));
        QVERIFY(panel.statusText().startsWith("Not recorded"));
        panel.setPair(0, 1);
        QVERIFY(panel.choose(PreferenceChoice::NoPreference));
        QCOMPARE(panel.choiceLines().size(), 2);

        QString asked;
        panel.setResetConfirmation([&](const QString& q) { asked = q; return false; });
        QVERIFY(!panel.reset());
        QVERIFY(asked.contains("music are kept"));
        QCOMPARE(panel.choiceLines().size(), 2);
        panel.setResetConfirmation([](const QString&) { return true; });
        QVERIFY(panel.reset());
        QVERIFY(panel.statusText().contains("unchanged"));
        QCOMPARE(panel.choiceLines().size(), 0);
        QCOMPARE(listCandidates(song, c1.record.task).take().size(), std::size_t(2));
        QVERIFY(store.read().take()->attemptsForSession(sid).take().empty());
    }
};

MG_QTEST_MAIN(test_preference_feedback_panel, TestPreferenceFeedbackPanel)
#include "test_preference_feedback_panel.moc"
