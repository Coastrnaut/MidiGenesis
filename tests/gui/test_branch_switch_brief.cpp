// The brief in the Brief tab is a draft of the branch shown (offscreen, real song folders in a temporary folder). After a switch of
// branch, and when another song is opened in the same window, the tab shows the brief stored there, so that the next change never
// stores one branch's or song's brief over another's. The oracle is what the closed song folder holds. No model, no network.
#include "mg_test_main.h"
#include <QDir>
#include <QFileInfo>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>

#include "brief_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kMain = QStringLiteral("A calm piano piece");
const QString kAlt = QStringLiteral("A fast drum study");

MainWindow::Options options(const QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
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
    auto service = isNew ? ws::WorkspaceService::create(*store.value(), "Briefs") : ws::WorkspaceService::open(*store.value());
    QVERIFY(service.ok());
    work(service.value());
}
std::string briefText(const QString& prompt) {
    composer::SongBrief b;
    b.prompt = prompt.toStdString();
    return composer::canonicalBriefText(b);
}
// A song with the branches main and alt and a brief with the given prompt on each (empty: none).
void makeSong(const QString& song, const QString& mainPrompt, const QString& altPrompt) {
    withSong(song, [&](ws::WorkspaceService& s) {
        QVERIFY(s.createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        if (!mainPrompt.isEmpty()) QVERIFY(ws::saveDraft(s, "main", composer::kBriefDraftKey, briefText(mainPrompt)).ok());
        if (!altPrompt.isEmpty()) QVERIFY(ws::saveDraft(s, "alt", composer::kBriefDraftKey, briefText(altPrompt)).ok());
    });
}
// The prompt of the brief the closed song folder holds for a branch; "(none)" without one.
QString promptOf(const QString& song, const char* branch) {
    QString prompt = QStringLiteral("(not read)");
    withSong(song, [&](ws::WorkspaceService& s) {
        auto d = ws::latestDrafts(s, branch);
        QVERIFY(d.ok());
        const auto text = d->get(composer::kBriefDraftKey);
        if (!text) {
            prompt = QStringLiteral("(none)");
            return;
        }
        auto b = composer::parseBrief(*text);
        QVERIFY(b.ok());
        prompt = QString::fromStdString(b->prompt);
    });
    return prompt;
}
BriefPanel* tabOf(MainWindow& w) {  // the window's own Brief tab, not the one of the New song window
    for (auto* p : w.findChildren<BriefPanel*>())
        for (QWidget* up = p->parentWidget(); up; up = up->parentWidget())
            if (up == &w) return p;
    return nullptr;
}
QString shown(MainWindow& w) { return QString::fromStdString(tabOf(w)->brief().prompt); }
void type(MainWindow& w, char c) {  // one character at the end of the description, as from the keyboard
    auto* edit = tabOf(w)->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt"));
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

class TestBranchSwitchBrief : public QObject {
    Q_OBJECT
private slots:
    void oneCharacterAfterASwitch() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow w(options(tmp, song));
            QVERIFY(tabOf(w));
            SWITCH(w, "alt");
            type(w, 'x');
            close(w);
        }
        QCOMPARE(promptOf(song, "alt"), kAlt + 'x');
        QCOMPARE(promptOf(song, "main"), kMain);
    }

    // Also what was typed last and is stored nowhere yet when the switch comes.
    void unsavedBriefStaysWithItsBranchAndComesBack() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow w(options(tmp, song));
            QCOMPARE(shown(w), kMain);
            type(w, 'm');
            SWITCH(w, "alt");
            QCOMPARE(shown(w), kAlt);
            type(w, 'a');
            SWITCH(w, "main");
            QCOMPARE(shown(w), kMain + 'm');
            type(w, 'n');
            close(w);
        }
        QCOMPARE(promptOf(song, "main"), kMain + "mn");
        QCOMPARE(promptOf(song, "alt"), kAlt + 'a');
    }

    // A branch without a brief shows an empty tab; looking at it stores nothing, and the other branch's brief doesn't go there.
    void branchWithoutABrief() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, QString());
        {
            MainWindow w(options(tmp, song));
            SWITCH(w, "alt");
            QCOMPARE(shown(w), QString());
            close(w);
        }
        QCOMPARE(promptOf(song, "alt"), QStringLiteral("(none)"));
        {
            MainWindow w(options(tmp, song));  // opens on alt, the branch shown last
            type(w, 'x');
            close(w);
        }
        QCOMPARE(promptOf(song, "alt"), QStringLiteral("x"));
        QCOMPARE(promptOf(song, "main"), kMain);
    }

    // A second song in the same window: its stored brief is shown, so the first song's brief doesn't go over it.
    void anotherSongInTheSameWindow() {
        QTemporaryDir tmp;
        const QString one = tmp.filePath("one.mgworkspace"), two = tmp.filePath("two.mgworkspace");
        makeSong(one, kMain, QString());
        makeSong(two, kAlt, QString());
        {
            MainWindow w(options(tmp, one));
            type(w, 'm');
            QVERIFY2(w.openSongWorkspace(two, QStringLiteral("Two")).ok(), qPrintable(w.statusBar()->currentMessage()));
            type(w, 'x');
            close(w);
        }
        QCOMPARE(promptOf(two, "main"), kAlt + 'x');
        QCOMPARE(promptOf(one, "main"), kMain + 'm');
    }

    // The song stays open, a version is made and undone: the brief belongs to the branch, not to the version.
    void undoLeavesTheBrief() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow w(options(tmp, song));
            type(w, 'm');
            Composition c;
            c.title = "Other";
            QVERIFY(w.document()->setComposition(c, QStringLiteral("other")));
            w.document()->undo();
            QCOMPARE(shown(w), kMain + 'm');
            close(w);
        }
        QCOMPARE(promptOf(song, "main"), kMain + 'm');
    }

    // A read-only window shows each branch's brief too; what is typed there is kept nowhere, so the switch leaves it in the tab.
    void readOnlyWindow() {
        QTemporaryDir tmp, second;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow owner(options(tmp, song));
            MainWindow w(options(second, song));
            QVERIFY(!owner.document()->workspaceReadOnly() && w.document()->workspaceReadOnly());
            SWITCH(w, "alt");
            QCOMPARE(shown(w), kAlt);
            type(w, 'x');
            SWITCH(w, "main");
            QCOMPARE(shown(w), kAlt + 'x');
            close(w);
            close(owner);
        }
        QCOMPARE(promptOf(song, "main"), kMain);
        QCOMPARE(promptOf(song, "alt"), kAlt);
    }

    // A brief that can't be stored (a draft holds at most 1 MiB) refuses the switch: it stays in the tab, alt's stays stored.
    void briefThatCannotBeStoredRefusesTheSwitch() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song, kMain, kAlt);
        {
            MainWindow w(options(tmp, song));
            composer::SongBrief big;
            big.prompt = std::string((1u << 20) + 1, 'a');
            tabOf(w)->setBrief(big);
            QVERIFY(!w.switchBranchInteractive("alt"));
            QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
            QVERIFY(tabOf(w)->brief().prompt == big.prompt);
            close(w);
        }
        QCOMPARE(promptOf(song, "main"), kMain);
        QCOMPARE(promptOf(song, "alt"), kAlt);
    }
};

MG_QTEST_MAIN(test_branch_switch_brief, TestBranchSwitchBrief)
#include "test_branch_switch_brief.moc"
