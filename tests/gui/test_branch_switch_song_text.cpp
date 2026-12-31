// The song text in the editor is a draft of the branch shown (offscreen, real song folders in a temporary folder). After a switch
// of branch the editor shows that branch's own draft, so that the next keystroke never stores one branch's text over another's.
// The oracle is what the closed song folder holds. No model, no network, no provider.
#include "mg_test_main.h"
#include <QDir>
#include <QFileInfo>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>

#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/workspace/plan_bridge.h"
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
};

MG_QTEST_MAIN(test_branch_switch_song_text, TestBranchSwitchSongText)
#include "test_branch_switch_song_text.moc"
