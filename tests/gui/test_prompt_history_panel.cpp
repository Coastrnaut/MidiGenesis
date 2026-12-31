// MG-450 prompt history panel (offscreen, real SQLite workspace): Plan song in a brief panel records one history entry
// before the plan request is emitted; spoken names; search narrows the list; Reuse fills the brief exactly and sends
// nothing; Delete with confirmation marks the entry deleted and leaves the head version unchanged; declining keeps it.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/qt/transport_counters.h"
#include "prompt_history_panel.h"

using namespace mg;
using namespace mg::gui;

class TestPromptHistoryPanel : public QObject {
    Q_OBJECT
private slots:
    void recordSearchReuseDelete() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "History").ok());
        BriefPanel brief(&doc);
        int planned = 0;
        bool recordedFirst = false;
        connect(&brief, &BriefPanel::planRequested, this, [&](const composer::BriefTicket&) {
            ++planned;
            auto list = composer::listPrompts(*doc.workspaceService());
            recordedFirst = list.ok() && !list.value().empty() && list.value()[0].brief &&
                            list.value()[0].brief->prompt == brief.brief().prompt;
        });
        composer::SongBrief a;
        a.prompt = "Warm piano with soft strings";
        a.genre = "piano_solo";
        brief.setBrief(a);
        QVERIFY(brief.planSong());
        QVERIFY(recordedFirst);
        composer::SongBrief b;
        b.prompt = "Bright synthwave drive";
        b.genre = "synthwave";
        brief.setBrief(b);
        QVERIFY(brief.planSong());
        QCOMPARE(planned, 2);

        PromptHistoryPanel panel(&doc, &brief);
        panel.show();
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.listedCount(), 2);
        panel.setQuery(QStringLiteral("STRINGS"));
        QCOMPARE(panel.listedCount(), 1);
        panel.setQuery(QString());
        QCOMPARE(panel.listedCount(), 2);

        const auto counters = mg::qt::transportCounters();
        auto list = composer::listPrompts(*doc.workspaceService());
        const qint64 older = list.value()[1].seq;
        QVERIFY(panel.selectSeq(older));
        QVERIFY(panel.reuseSelected());
        QVERIFY(brief.brief() == a);
        QCOMPARE(planned, 2);  // reuse starts nothing
        QCOMPARE(mg::qt::transportCounters().attempts, counters.attempts);

        const auto head = doc.workspaceService()->snapshot(doc.bridge()->branch()).value().token.str();
        panel.setConfirmHook([] { return false; });
        QVERIFY(panel.selectSeq(older));
        QVERIFY(!panel.eraseSelected());
        QVERIFY(composer::reusePrompt(*doc.workspaceService(), older).ok());
        panel.setConfirmHook([] { return true; });
        QVERIFY(panel.selectSeq(older));
        QVERIFY(panel.eraseSelected());
        QVERIFY(panel.statusText().contains(QStringLiteral("backups")));
        QCOMPARE(composer::reusePrompt(*doc.workspaceService(), older).error().code, std::string("composer.history.erased"));
        QCOMPARE(doc.workspaceService()->snapshot(doc.bridge()->branch()).value().token.str(), head);
        panel.setQuery(QStringLiteral("strings"));
        QCOMPARE(panel.listedCount(), 0);
    }

    // MG-4521: a request that became a song plan leaves its words in the saved plan. "Delete words" erases the history entry only; the question
    // and the answer both say where the words remain.
    void deletingNamesTheCopiesThatStay() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "History").ok());
        BriefPanel brief(&doc);
        composer::SongBrief b;
        b.prompt = "Warm piano with a marmalade word";
        brief.setBrief(b);
        QVERIFY(brief.planSong());
        orch::PlanEditor plans(*doc.workspaceService());
        const auto saved = plans.save("", composer::planDraftFromBrief(b), "", orch::TaskActor::user());
        QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());

        PromptHistoryPanel panel(&doc, &brief);
        QString question;
        auto answer = [&question](int key) {  // 0: the Yes button
            QTimer::singleShot(0, qApp, [&question, key] {
                auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                if (!box) return;
                question = box->text();
                if (key) QTest::keyClick(box, static_cast<Qt::Key>(key));
                else box->button(QMessageBox::Yes)->click();
            });
        };
        const qint64 seq = composer::listPrompts(*doc.workspaceService()).value()[0].seq;
        for (const int key : {int(Qt::Key_Return), int(Qt::Key_Escape)}) {  // FR-005: No is the answer; the words are still there
            question.clear();
            answer(key);
            QVERIFY(panel.selectSeq(seq));
            QVERIFY(!panel.eraseSelected());
            QVERIFY(composer::reusePrompt(*doc.workspaceService(), seq).ok());
            for (const char* place : {"other entries", "brief", "song plans", "composer sessions", "title or folder name", "Archives you make later"})
                QVERIFY2(question.contains(QString::fromLatin1(place)), qPrintable(question));
        }
        answer(0);
        QVERIFY(panel.eraseSelected());

        const auto left = plans.load(saved.value().id);
        QVERIFY(left.ok());
        QVERIFY(left.value().draft.brief.prompt.find("marmalade") != std::string::npos);  // the copy that stays
        for (const char* place : {"other entries", "brief", "song plans", "composer sessions", "title or folder name", "backups", "later", "only added to"})
            QVERIFY2(panel.statusText().contains(QString::fromLatin1(place)), qPrintable(panel.statusText()));
    }
};

MG_QTEST_MAIN(test_prompt_history_panel, TestPromptHistoryPanel)
#include "test_prompt_history_panel.moc"
