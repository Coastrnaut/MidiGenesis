// MG-503 candidate annotation panel (offscreen): spoken names; typing a note, ticking Favourite and entering tags then
// Save (keyboard) stores version 1 with normalized tags while the music and branch heads stay unchanged; the list
// filters by tag and favourites; an invalid tag is refused with nothing stored; Clear names the history notice.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "candidate_annotation_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestCandidateAnnotationPanel : public QObject {
    Q_OBJECT
private slots:
    void annotateByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "annotate", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
        const auto mainBefore = song.snapshot("main").take().token.str();

        CandidateAnnotationPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setCandidate(QString::fromStdString(c1.recordHash)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* note = panel.findChild<QPlainTextEdit*>("candidateAnnotationNote");
        note->setFocus();
        QTest::keyClicks(note, "nice groove");
        auto* fav = panel.findChild<QCheckBox*>("candidateAnnotationFavorite");
        fav->setFocus();
        QTest::keyClick(fav, Qt::Key_Space);
        QVERIFY(panel.favorite());
        auto* tags = panel.findChild<QLineEdit*>("candidateAnnotationTags");
        tags->setFocus();
        QTest::keyClicks(tags, "Keeper, darker");
        auto* save = panel.findChild<QPushButton*>("candidateAnnotationSave");
        save->setFocus();
        QTest::keyClick(save, Qt::Key_Space);
        QVERIFY2(panel.statusText().contains("version 1"), qPrintable(panel.statusText()));
        QCOMPARE(panel.tags(), QString("darker, keeper"));
        auto a = candidateAnnotation(song, c1.recordHash).take();
        QVERIFY(a && a->content.note == "nice groove" && a->content.favorite);
        QCOMPARE(song.snapshot("main").take().token.str(), mainBefore);

        // Second candidate: tag only; filters.
        QVERIFY(panel.setCandidate(QString::fromStdString(c2.recordHash)));
        panel.setTags("darker");
        QVERIFY(panel.save());
        QCOMPARE(panel.listLines().size(), 2);
        panel.setFavoritesOnly(true);
        QCOMPARE(panel.listLines().size(), 1);
        QVERIFY(panel.listLines().front().startsWith(QString::fromStdString(c1.recordHash.substr(0, 12))));
        panel.setFavoritesOnly(false);
        panel.setTagFilter("keeper");
        QCOMPARE(panel.listLines().size(), 1);
        panel.setTagFilter({});

        // Invalid tag refused, nothing stored.
        panel.setTags("bad;tag");
        QVERIFY(!panel.save());
        QVERIFY(panel.statusText().startsWith("Not saved"));
        QCOMPARE(annotationHistory(song, c2.recordHash).take().size(), std::size_t(1));

        // Clear.
        QVERIFY(panel.clear());
        QVERIFY(panel.statusText().contains("history"));
        QVERIFY(panel.note().isEmpty() && !panel.favorite());
        QCOMPARE(panel.listLines().size(), 1);
    }
};

MG_QTEST_MAIN(test_candidate_annotation_panel, TestCandidateAnnotationPanel)
#include "test_candidate_annotation_panel.moc"
