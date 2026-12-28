// MG-456 inline correction panel (offscreen): spoken names; Request correction (keyboard) creates a child candidate of
// the same task while the original stays loadable and byte-identical; the lineage list shows original -> corrected;
// an invalid request is reported and stores no child.
#include "mg_test_main.h"
#include <QLineEdit>
#include <QPushButton>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "inline_correction_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestInlineCorrectionPanel : public QObject {
    Q_OBJECT
private slots:
    void correctByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "correct", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();
        const auto parentBefore = loadCandidate(song, parent.recordHash).take();

        InlineCorrectionPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setCandidate(QString::fromStdString(parent.recordHash)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.lineageLines().front().contains("No corrections yet"));

        // Invalid: no instruction text.
        panel.setBars(1, 1);
        panel.setTracks({"Bass"});
        panel.setCorrection(NativeCorrectionKind::Transpose, 2);
        QVERIFY(!panel.requestCorrection());
        QVERIFY(panel.statusText().startsWith("Not done"));
        QCOMPARE(listCandidates(song, parent.record.task).take().size(), std::size_t(1));

        auto* text = panel.findChild<QLineEdit*>("inlineCorrectionText");
        text->setFocus();
        QTest::keyClicks(text, "raise the passing tone");
        auto* request = panel.findChild<QPushButton*>("inlineCorrectionRequest");
        request->setFocus();
        QTest::keyClick(request, Qt::Key_Space);
        QVERIFY2(!panel.lastChild().isEmpty(), qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("is unchanged"));
        QCOMPARE(listCandidates(song, parent.record.task).take().size(), std::size_t(2));
        QVERIFY(panel.lineageLines().front().contains("corrected into"));
        const auto parentAfter = loadCandidate(song, parent.recordHash).take();
        QVERIFY(parentAfter.record == parentBefore.record && parentAfter.patch == parentBefore.patch);
        auto chain = lineageChain(song, parent.record.task, panel.lastChild().toStdString()).take();
        QCOMPARE(chain.size(), std::size_t(2));
        QCOMPARE(chain.front(), parent.recordHash);
    }

    // MG-5278: the store fails at one write of the correction; the person presses the button again and gets the correction.
    void pressedAgainAfterAFailedWrite() {
        for (int through = 0; through < 3; ++through) {  // the request, the version, the correction with its link
            ws::MemoryWorkspaceStore store;
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::create(store, "correct", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            SessionService sessions(store, ids, mgtest::StepClock{});
            const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
            const auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();
            InlineCorrectionPanel panel(song);
            QVERIFY(panel.setCandidate(QString::fromStdString(parent.recordHash)));
            panel.setBars(1, 1);
            panel.setTracks({"Bass"});
            panel.setCorrection(NativeCorrectionKind::Transpose, 2);
            panel.setInstructionText("raise the passing tone");
            auto* request = panel.findChild<QPushButton*>("inlineCorrectionRequest");

            store.failCommitAfterForTest(through);
            request->click();
            QVERIFY(panel.lastChild().isEmpty());
            QCOMPARE(listCandidates(song, parent.record.task).take().size(), std::size_t(1));
            store.failCommitAfterForTest(-1);
            request->click();
            QVERIFY2(!panel.lastChild().isEmpty(), qPrintable(panel.statusText()));
            QCOMPARE(listCandidates(song, parent.record.task).take().size(), std::size_t(2));
            QCOMPARE(correctionRequests(song, parent.record.task).take().size(), std::size_t(1));
            QCOMPARE(panel.lineageLines().size(), 1);
            QVERIFY(panel.lineageLines().front().contains("corrected into"));
        }
    }
};

MG_QTEST_MAIN(test_inline_correction_panel, TestInlineCorrectionPanel)
#include "test_inline_correction_panel.moc"
