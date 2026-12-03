// MG-450 prompt history panel (offscreen, real SQLite workspace): Plan song in a brief panel records one history entry
// before the plan request is emitted; spoken names; search narrows the list; Reuse fills the brief exactly and sends
// nothing; Delete with confirmation marks the entry deleted and leaves the head version unchanged; declining keeps it.
#include "mg_test_main.h"
#include <QLineEdit>
#include <QListWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/composer/prompt_history.h"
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
};

MG_QTEST_MAIN(test_prompt_history_panel, TestPromptHistoryPanel)
#include "test_prompt_history_panel.moc"
