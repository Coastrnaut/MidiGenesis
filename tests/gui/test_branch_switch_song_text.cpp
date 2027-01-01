// The song text in the editor is a draft of the branch shown (offscreen, real song folders in a temporary folder). After a switch
// of branch the editor shows that branch's own draft, so that the next keystroke never stores one branch's text over another's.
// The oracle is what the closed song folder holds. No model, no network, no provider.
// MG-5220: the text of a branch on which an AI session stored results; an applied text is no draft; an older text is named.
#include "mg_test_main.h"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <memory>
#include <optional>

#include "../core_standalone/autonomous_stage_fixture.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr const char* kKey = "mgl.source";
const QString kMain = QStringLiteral("MGL 1\nCOMPOSITION \"Main idea\"\n");
const QString kAlt = QStringLiteral("MGL 1\nCOMPOSITION \"Other idea\"\n");

MainWindow::Options options(const QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = song;
    return o;
}

// Works on the closed song folder through the service.
void withSong(const QString& song, const std::function<void(ws::WorkspaceService&)>& work) {
    QVERIFY(QDir().mkpath(song));
    const QString file = QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName));
    const bool isNew = !QFileInfo::exists(file);
    auto store = ws::SqliteWorkspaceStore::open(file.toStdString());
    QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
    auto service = isNew ? ws::WorkspaceService::create(*store.value(), "Texts") : ws::WorkspaceService::open(*store.value());
    QVERIFY(service.ok());
    work(service.value());
}
// A song with the branches main and alt and the given drafts (empty: none).
void makeSong(const QString& song, const QString& mainText, const QString& altText) {
    withSong(song, [&](ws::WorkspaceService& s) {
        QVERIFY(s.createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        if (!mainText.isEmpty()) QVERIFY(ws::saveDraft(s, "main", kKey, mainText.toStdString()).ok());
        if (!altText.isEmpty()) QVERIFY(ws::saveDraft(s, "alt", kKey, altText.toStdString()).ok());
    });
}
// The draft the closed song folder holds for a branch; "(none)" without one.
QString draftOf(const QString& song, const char* branch) {
    QString text = QStringLiteral("(not read)");
    withSong(song, [&](ws::WorkspaceService& s) {
        auto d = ws::latestDrafts(s, branch);
        QVERIFY(d.ok());
        const auto t = d->get(kKey);
        text = t ? QString::fromStdString(*t) : QStringLiteral("(none)");
    });
    return text;
}
void type(MainWindow& w, char c) {  // one character at the end of the editor, as from the keyboard
    auto* edit = w.mglEditor()->findChild<QPlainTextEdit*>(QStringLiteral("mglText"));
    QVERIFY(edit);
    edit->moveCursor(QTextCursor::End);
    QTest::keyClick(edit, c);
}
void close(MainWindow& w) {
    w.setCloseDecider([] { return 1; });
    QVERIFY(w.close());
}
// What an older program left: a record of a run without texts, then the start mark of a window that found none.
void hideTexts(ws::WorkspaceService& s, const char* branch) {
    ws::DraftBundle view;
    QVERIFY(view.set("session.view", "{\"track\":1}").ok());
    QVERIFY(s.checkpoint(branch, ws::CheckpointReason::Stage, std::nullopt, ws::Actor::user()).ok());
    QVERIFY(s.checkpoint(branch, ws::CheckpointReason::Stage, ws::DraftBundle{}.dump(), ws::Actor::user()).ok());
    QVERIFY(s.checkpoint(branch, ws::CheckpointReason::Timer, view.dump(), ws::Actor::user()).ok());
}
bool compilePlan(ws::WorkspaceService& s, const std::string& plan) {
    auto bridge = ws::DocumentBridge::attach(s);
    return bridge.ok() && ws::compilePlan(bridge.value(), ws::CompileRequest{plan, 7, bridge->token(), "compile"}).ok();
}
#define SWITCH(w, name) QVERIFY2((w).switchBranchInteractive(name), qPrintable((w).statusBar()->currentMessage()))
}  // namespace

class TestBranchSwitchSongText : public QObject {
    Q_OBJECT
private slots:
    void oneCharacterAfterASwitch() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow w(options(tmp, song));
            QCOMPARE(w.mglEditor()->planText(), kMain);
            SWITCH(w, "alt");
            type(w, 'x');
            close(w);
        }
        QCOMPARE(draftOf(song, "alt"), kAlt + 'x');
        QCOMPARE(draftOf(song, "main"), kMain);
    }

    // Also the text that was typed last and is stored nowhere yet when the switch comes.
    void unsavedTextStaysWithItsBranchAndComesBack() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow w(options(tmp, song));
            type(w, 'm');
            SWITCH(w, "alt");
            QCOMPARE(w.mglEditor()->planText(), kAlt);
            type(w, 'a');
            SWITCH(w, "main");
            QCOMPARE(w.mglEditor()->planText(), kMain + 'm');
            type(w, 'n');
            SWITCH(w, "alt");
            QCOMPARE(w.mglEditor()->planText(), kAlt + 'a');
            close(w);
        }
        QCOMPARE(draftOf(song, "main"), kMain + "mn");
        QCOMPARE(draftOf(song, "alt"), kAlt + 'a');
    }

    // The other branch's draft is exactly the text in the editor, so the text shown doesn't change. Ctrl+Z there must not bring
    // back the text of the branch before.
    void undoAfterASwitchToTheSameText() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kMain + 'm');
        {
            MainWindow w(options(tmp, song));
            auto* edit = w.mglEditor()->findChild<QPlainTextEdit*>(QStringLiteral("mglText"));
            QVERIFY(edit);
            type(w, 'm');
            QVERIFY(edit->document()->isUndoAvailable());
            SWITCH(w, "alt");
            QCOMPARE(w.mglEditor()->planText(), kMain + 'm');
            QTest::keyClick(edit, Qt::Key_Z, Qt::ControlModifier);
            QCOMPARE(w.mglEditor()->planText(), kMain + 'm');
            type(w, 'a');
            QTest::keyClick(edit, Qt::Key_Z, Qt::ControlModifier);  // Undo works for what is typed on this branch
            QCOMPARE(w.mglEditor()->planText(), kMain + 'm');
            close(w);
        }
        QCOMPARE(draftOf(song, "alt"), kMain + 'm');
        QCOMPARE(draftOf(song, "main"), kMain + 'm');
    }

    // A branch without a draft starts with an empty editor; the other branch's text isn't stored there.
    void branchWithoutADraft() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, QString());
        {
            MainWindow w(options(tmp, song));
            SWITCH(w, "alt");
            type(w, 'x');
            close(w);
        }
        QCOMPARE(draftOf(song, "alt"), QStringLiteral("x"));
        QCOMPARE(draftOf(song, "main"), kMain);
    }

    // Text typed before a song without a draft was opened is in no draft yet: the switch stores it on the branch it leaves.
    void textFromBeforeTheSongWasOpened() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, QString(), kAlt);
        {
            MainWindow w(options(tmp, QString()));
            w.mglEditor()->setPlanText(kMain);
            QVERIFY2(w.openSongWorkspace(song, QStringLiteral("Texts")).ok(), qPrintable(w.statusBar()->currentMessage()));
            QCOMPARE(w.mglEditor()->planText(), kMain);
            SWITCH(w, "alt");
            QCOMPARE(w.mglEditor()->planText(), kAlt);
            SWITCH(w, "main");
            QCOMPARE(w.mglEditor()->planText(), kMain);
            close(w);
        }
        QCOMPARE(draftOf(song, "main"), kMain);
        QCOMPARE(draftOf(song, "alt"), kAlt);
    }

    // A read-only window shows each branch's draft too; a text typed there is kept nowhere, so the switch leaves it in the editor.
    void readOnlyWindow() {
        QTemporaryDir tmp, second;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow owner(options(tmp, song));
            MainWindow w(options(second, song));
            QVERIFY(!owner.document()->workspaceReadOnly() && w.document()->workspaceReadOnly());
            QCOMPARE(w.mglEditor()->planText(), kMain);
            SWITCH(w, "alt");
            QCOMPARE(w.mglEditor()->planText(), kAlt);
            type(w, 'x');
            SWITCH(w, "main");
            QCOMPARE(w.mglEditor()->planText(), kAlt + 'x');
            close(w);
            close(owner);
        }
        QCOMPARE(draftOf(song, "main"), kMain);
        QCOMPARE(draftOf(song, "alt"), kAlt);
    }

    // A refused switch leaves the editor as it is.
    void refusedSwitch() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        MainWindow w(options(tmp, song));
        type(w, 'm');
        QVERIFY(!w.switchBranchInteractive("missing"));
        QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
        QCOMPARE(w.mglEditor()->planText(), kMain + 'm');
    }

    // The dialog offers the branch in front first, so OK there is a "switch" to the same branch: Ctrl+Z keeps its steps.
    void switchToTheBranchInFrontKeepsUndo() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        MainWindow w(options(tmp, song));
        auto* edit = w.mglEditor()->findChild<QPlainTextEdit*>(QStringLiteral("mglText"));
        QVERIFY(edit);
        type(w, 'm');
        QVERIFY(w.switchBranchInteractive("main"));
        QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
        QCOMPARE(w.mglEditor()->planText(), kMain + 'm');
        QTest::keyClick(edit, Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(w.mglEditor()->planText(), kMain);
    }

    // MG-5220 AC-1, AC-4: an autonomous session stores its results on its own branch while main is in front, and the studio stops
    // without a close. The plan and the resume record of a paid run are still there, and the editor shows the plan on its branch.
    void stageWithAnotherBranchInFront() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        withSong(song, [](ws::WorkspaceService& s) {
            auto bridge = ws::DocumentBridge::attach(s);
            QVERIFY(bridge.ok() && bridge->edit(mgtest::modeSong(), "seed").ok());
        });
        makeSong(song, kMain, kAlt);
        withSong(song, [](ws::WorkspaceService& s) {
            QVERIFY(ws::saveDraft(s, "alt", composer::kRunRecordDraftKey, "resume record").ok());
        });
        {
            auto w = std::make_unique<MainWindow>(options(tmp, song));
            QCOMPARE(w->document()->activeBranch(), QStringLiteral("main"));
            ws::WorkspaceService& s = *w->document()->workspaceService();
            orch::SessionService sessions(s.store());
            ws::RequestJournal journal(s.store());
            orch::AutonomousMode autonomy(s, sessions, journal);
            const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "alt");
            QVERIFY(sid.ok());
            QVERIFY(autonomy.start(sid.value(), {50, 3600, 0}, orch::AcceptancePolicy::StageValid, orch::TaskActor::user(), "go").ok());
            QVERIFY(mgtest::stageOneResult(s, sessions, autonomy, sid.value(), "alt"));
            const auto staged = s.latestCheckpoint("alt");
            QVERIFY(staged.ok() && staged.value() && staged.value()->draft);
            QVERIFY(mgtest::runAlbumLoop(s, sessions, autonomy, sid.value(), 1));
            const auto looped = s.latestCheckpoint("alt");
            QVERIFY(looped.ok() && looped.value() && looped.value()->draft == staged.value()->draft);
            QVERIFY(!(looped.value()->record.id == staged.value()->record.id));
            QCOMPARE(w->document()->activeBranch(), QStringLiteral("main"));
            w.reset();  // no close
        }
        withSong(song, [](ws::WorkspaceService& s) {
            const auto d = ws::latestDrafts(s, "alt");
            QVERIFY(d.ok() && d->get(composer::kRunRecordDraftKey) == std::string("resume record"));
        });
        MainWindow w(options(tmp, song));
        QCOMPARE(w.mglEditor()->planText(), kMain);
        SWITCH(w, "alt");
        QCOMPARE(w.mglEditor()->planText(), kAlt);
        close(w);
    }

    // MG-5220 AC-5: a plan from which a version was made isn't called a draft, also when the song has gone on since.
    void appliedPlanIsNoDraft() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        const std::string first = mgtest::smallPlan("First"), second = mgtest::smallPlan("Second");
        makeSong(song, QString::fromStdString(first), kAlt);
        withSong(song, [&](ws::WorkspaceService& s) { QVERIFY(compilePlan(s, first) && compilePlan(s, second)); });
        const QString applied = QStringLiteral("Editor text: already compiled into a version of this song."), draft = QStringLiteral("draft (not compiled)");
        MainWindow w(options(tmp, song));
        const auto line = [&] { return w.mglEditor()->planStateText(); };
        QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(first));
        QVERIFY2(line().contains(applied) && !line().contains(draft), qPrintable(line()));
        SWITCH(w, "alt");
        QVERIFY2(line().contains(draft) && !line().contains(applied), qPrintable(line()));
        SWITCH(w, "main");
        QVERIFY2(line().contains(applied) && !line().contains(draft), qPrintable(line()));
        type(w, 'x');
        QVERIFY2(line().contains(draft) && !line().contains(applied), qPrintable(line()));
        close(w);
    }

    // MG-5220: texts that an older program had hidden are back, and the window says from when they are. Once, and never for an emptied text.
    void olderTextIsNamed() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        QString savedMain, savedAlt;
        withSong(song, [&](ws::WorkspaceService& s) {
            QVERIFY(s.createBranch("emptied", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            QVERIFY(ws::saveDraft(s, "emptied", kKey, kAlt.toStdString()).ok() && ws::saveDraft(s, "emptied", kKey, "").ok());
            const auto brief = ws::saveDraft(s, "main", composer::kBriefDraftKey, "a slow waltz");
            const auto plan = s.latestCheckpoint("alt");
            QVERIFY(brief.ok() && plan.ok() && plan.value());
            const auto shown = [](ws::UtcTime t) { return QLocale().toString(QDateTime::fromMSecsSinceEpoch(t.ms), QLocale::ShortFormat); };
            savedMain = shown(brief.value().createdAt);
            savedAlt = shown(plan.value()->record.createdAt);
            for (const char* branch : {"main", "alt", "emptied"}) hideTexts(s, branch);
        });
        const QString words = QStringLiteral("An earlier opening of this song did not show what had been typed on branch ");
        {
            MainWindow w(options(tmp, song));
            const auto status = [&] { return w.statusBar()->currentMessage(); };
            QCOMPARE(w.mglEditor()->planText(), kMain);
            QTRY_VERIFY2(status().contains(words + "main. It is back, as it was saved on " + savedMain + ": brief, song text."), qPrintable(status()));
            SWITCH(w, "alt");
            QCOMPARE(w.mglEditor()->planText(), kAlt);
            QTRY_VERIFY2(status().contains(words + "alt. It is back, as it was saved on " + savedAlt + ": song text."), qPrintable(status()));
            SWITCH(w, "emptied");
            QTest::qWait(100);
            QCOMPARE(w.mglEditor()->planText(), QString());
            QVERIFY2(!status().contains(words), qPrintable(status()));
            SWITCH(w, "main");
            close(w);
        }
        MainWindow w(options(tmp, song));
        QTest::qWait(100);
        QCOMPARE(w.mglEditor()->planText(), kMain);
        QVERIFY2(!w.statusBar()->currentMessage().contains(words), qPrintable(w.statusBar()->currentMessage()));
        close(w);
    }
};

MG_QTEST_MAIN(test_branch_switch_song_text, TestBranchSwitchSongText)
#include "test_branch_switch_song_text.moc"
