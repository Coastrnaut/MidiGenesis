// MG-4806: "Ask AI for a plan" lists the brief in the prompt history before the AI is asked; no entry, no request. The
// person's way: the studio window offscreen, a scripted MOCK as the AI, a song folder in the test's own temporary folder.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QListWidget>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "counting_key_store.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "prompt_history_panel.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<ai::ScriptedModelProvider> mock;
    AiSongFlow* flow = nullptr;
    composer::SongBrief brief;
    std::size_t listedAtAsk = 0;  // entries when the AI connection was taken, just before the request

    explicit Studio(bool otherModel = false, std::size_t longer = 0) {
        MainWindow::Options o;
        o.credentialStore = std::make_shared<mgtest::CountingStore>();  // MG-4741: never the person's keys
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = "studio2";
        o.workspaceDir = d.filePath("song.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
        ai::StructuredResponse r;
        for (const auto& e : mgl::modelExamples())
            if (e.id == "minimal_form") r.text = e.text;
        r.stopReason = ai::StopReason::EndTurn;
        if (otherModel) {  // as the chain hands on the answer of a model that isn't the pinned one
            r.refusedText = r.text + std::string(longer, ' ');
            r.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, ai::kPinMismatchCode, "the answer came from model-b, not from the pinned model-a", 200);
        }
        mock = std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
        flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([this] {
            listedAtAsk = entries().size();
            return AiSongFlow::Connection{mock, {}, {}};
        });
        w->composeWithAi();
        QTest::qWait(20);
        brief.prompt = "A warm evening song with a walking bass line.";
        brief.tempo = 96;
        brief.genre = "jazz";
        briefPanel()->setBrief(brief);
    }
    ws::WorkspaceService& svc() const { return *w->document()->workspaceService(); }
    std::vector<composer::PromptEntry> entries() const { return composer::listPrompts(svc()).value(); }
    BriefPanel* briefPanel() const { return w->findChild<BriefPanel*>(); }
    bool ask() {
        const bool sent = flow->askForPlan();
        flow->waitForIdle();
        QTest::qWait(20);
        return sent;
    }
    // The person opens the History tab.
    PromptHistoryPanel* history() const {
        auto* tabs = w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == "history") tabs->setCurrentIndex(i);
        auto* p = w->findChild<PromptHistoryPanel*>("promptHistoryPanel");
        p->setConfirmHook([] { return true; });
        return p;
    }
    static void press(PromptHistoryPanel* p, const char* button) { p->findChild<QPushButton*>(button)->click(); }
};
}  // namespace

class TestMg4806AiPlanInHistory : public QObject {
    Q_OBJECT
private slots:
    void listedReusedDeleted() {
        Studio s;
        QCOMPARE(s.history()->listedCount(), 0);  // read once while it was empty
        QVERIFY2(s.ask(), qPrintable(s.flow->statusText()));
        QCOMPARE(s.mock->calls(), 1);
        QCOMPARE(s.listedAtAsk, std::size_t(1));
        const auto all = s.entries();
        QCOMPARE(all.size(), std::size_t(1));
        QVERIFY(all[0].brief && *all[0].brief == s.brief);

        auto* p = s.history();
        QVERIFY(p->isVisible());
        QCOMPARE(p->listedCount(), 1);
        QVERIFY(p->findChild<QListWidget*>("promptHistoryList")->item(0)->text().contains("A warm evening song"));
        s.briefPanel()->setBrief(composer::SongBrief{});
        Studio::press(p, "promptHistoryReuse");
        QVERIFY(s.briefPanel()->brief() == s.brief);
        QCOMPARE(s.mock->calls(), 1);

        Studio::press(p, "promptHistoryDelete");
        QVERIFY(s.entries()[0].erased() && !s.entries()[0].brief);
        QVERIFY(!p->findChild<QListWidget*>("promptHistoryList")->item(0)->text().contains("warm evening"));
        p->setQuery("warm");
        QCOMPARE(p->listedCount(), 0);
    }

    // MG-4969: the plan of another model than the pinned one is kept as a refused plan and is no proposal.
    void otherModelPlanIsRefusedAndKept() {
        Studio s(true);
        QVERIFY2(s.ask(), qPrintable(s.flow->statusText()));
        QCOMPARE(s.mock->calls(), 1);
        const auto kept = s.flow->refusedAttempt();
        QVERIFY(kept && !kept->draft);
        for (const auto& e : mgl::modelExamples())
            if (e.id == "minimal_form") QVERIFY(kept->refusedMgl.find("MGL 1") == 0 && e.text.find(kept->refusedMgl.substr(0, 40)) != std::string::npos);
        const QString said = s.flow->statusText();
        QVERIFY2(said.contains("the model's plan was not used: the answer came from model-b, not from the pinned model-a"), qPrintable(said));
        QVERIFY2(said.contains("choose Show refused plan"), qPrintable(said));

        // A plan that is too long to be checked: both models are named too, and its beginning is kept.
        Studio big(true, orch::kMaxLlmPlanReplyBytes);
        QVERIFY2(big.ask(), qPrintable(big.flow->statusText()));
        const auto beginning = big.flow->refusedAttempt();
        QVERIFY(beginning && !beginning->draft && beginning->refusedMgl.size() == orch::kMaxLlmPlanReplyBytes);
        QCOMPARE(QString::fromStdString(beginning->refusedMgl).trimmed(), QString::fromStdString(kept->refusedMgl).trimmed());
        QVERIFY2(big.flow->statusText().contains("the answer came from model-b, not from the pinned model-a. The plan is larger than 64 KiB, so only its beginning is kept"),
                 qPrintable(big.flow->statusText()));
    }

    void fullHistorySendsNothing() {
        Studio s;
        {
            const auto head = s.svc().snapshot("main");
            QVERIFY(head.ok());
            auto tx = s.svc().store().write();
            QVERIFY(tx.ok());
            ws::PromptRecord r;
            r.branch = head->branch.id;
            r.revision = head->revision.id;
            r.source = "plan";
            r.promptText = "an older request";
            composer::SongBrief old;
            old.prompt = r.promptText;
            r.briefJson = composer::canonicalBriefText(old);
            r.createdAt = ws::utcNow();
            for (std::size_t i = 0; i < composer::kMaxPromptHistory; ++i) QVERIFY(tx.value()->insertPrompt(r).ok());
            QVERIFY(tx.value()->commit().ok());
        }
        QVERIFY(!s.ask());
        QCOMPARE(s.mock->calls(), 0);
        QCOMPARE(s.entries().size(), composer::kMaxPromptHistory);
        const QString said = s.flow->statusText();
        QCOMPARE(said, QStringLiteral("Nothing was asked. The brief is saved as a draft, but the history is full (5000 entries): delete entries you no longer need, then ask again."));  // MG-5256
        QVERIFY(composer::loadBriefDraft(s.svc(), "main").value() == std::optional(s.brief));

        Studio::press(s.history(), "promptHistoryDelete");  // as the text says
        QVERIFY2(s.ask(), qPrintable(s.flow->statusText()));
        QCOMPARE(s.mock->calls(), 1);
    }

    // MG-5256: another reason keeps its own words; the advice to delete entries would be wrong there.
    void anotherReasonIsNamed() {
        Studio s;
        {
            auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg5256"));
            db.setDatabaseName(s.d.filePath(QStringLiteral("song.mgworkspace/") + QLatin1String(ws::kDatabaseFileName)));
            QVERIFY(db.open());
            QVERIFY(QSqlQuery(db).exec(QStringLiteral("CREATE TRIGGER mg5256 BEFORE INSERT ON prompt_history BEGIN SELECT RAISE(ABORT, 'no space left'); END")));
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg5256"));
        QVERIFY(!s.ask());
        QCOMPARE(s.mock->calls(), 0);
        const QString said = s.flow->statusText();
        QVERIFY2(said.startsWith("Nothing was asked: ") && !said.contains("delete entries"), qPrintable(said));
    }
};

MG_QTEST_MAIN(test_mg4806_ai_plan_in_history, TestMg4806AiPlanInHistory)
#include "test_mg4806_ai_plan_in_history.moc"
