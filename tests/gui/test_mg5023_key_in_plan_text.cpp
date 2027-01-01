// MG-5023: a text that looks like an access key, typed into the plan text, is stored in no draft and in no version, and the editor says
// why. What an earlier version stored loses only the key. Studio window, offscreen; the key is made up. Nothing is contacted.
#include "mg_test_main.h"

#include <QDir>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "brief_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "quick_start_wizard.h"
#include "raw_checkpoint.h"

using namespace mg;
using namespace mg::gui;

namespace {
const std::string kMain = "a slow song for the main branch", kIdea = "a fast song for the idea";
const QString kKey = QStringLiteral("sk-ant-fake0123456789");  // made up
const QString kOnlyHere = QStringLiteral("Not stored with the song: The plan text contains something that looks like an access key; remove it. This text is only in this window.");

composer::SongBrief brief(const std::string& prompt) {
    composer::SongBrief b;
    b.prompt = prompt;
    return b;
}

struct Song {
    QTemporaryDir d;
    QString dir() const { return d.filePath("song.mgworkspace"); }

    // A stored song: the branch "idea" beside main, each with the brief given (empty: none).
    void make(const std::string& mainBrief, const std::string& ideaBrief) {
        QVERIFY(QDir().mkpath(dir()));
        auto store = ws::SqliteWorkspaceStore::open(QDir(dir()).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toUtf8().toStdString());
        QVERIFY(store.ok());
        auto song = ws::WorkspaceService::create(*store.value(), "Briefs");
        QVERIFY(song.ok());
        QVERIFY(song->createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        for (const auto& [branch, text] : {std::pair<const char*, std::string>{"main", mainBrief}, {"idea", ideaBrief}})
            if (!text.empty()) QVERIFY(ws::saveDraft(song.value(), branch, composer::kBriefDraftKey, composer::canonicalBriefText(brief(text))).ok());
    }
    // Drafts as an earlier version of the program left them, without its successors' checks.
    void storeAsBefore(const std::vector<std::pair<std::string, std::string>>& drafts) {
        auto store = ws::SqliteWorkspaceStore::open(QDir(dir()).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toUtf8().toStdString());
        QVERIFY(store.ok());
        auto song = ws::WorkspaceService::open(*store.value());
        QVERIFY(song.ok());
        ws::DraftBundle b;
        for (const auto& [key, text] : drafts) QVERIFY(b.set(key, text).ok());
        QVERIFY(mgtest::storeRawDraft(song.value(), "main", b.dump()).ok());
    }
    // A window with this song open, or one that has no song yet.
    std::unique_ptr<MainWindow> window(bool withSong = true) const {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        if (withSong) o.workspaceDir = dir();
        return std::make_unique<MainWindow>(o);
    }
};

// The composer's panel; the New song window has one of its own.
BriefPanel* panel(MainWindow& w) {
    for (auto* p : w.findChildren<BriefPanel*>())
        if (!qobject_cast<QuickStartWizard*>(p->window())) return p;
    return nullptr;
}
std::string shown(MainWindow& w) { return panel(w)->brief().prompt; }
void typePlan(MainWindow& w, const QString& text) { w.mglEditor()->textEdit()->setPlainText(text); }
QString storedPlan(MainWindow& w) {
    auto drafts = ws::latestDrafts(*w.document()->workspaceService(), "main");
    return drafts.ok() ? QString::fromStdString(drafts->get("mgl.source").value_or("")) : QString();
}
}  // namespace

class TestMg5023KeyInPlanText : public QObject {
    Q_OBJECT
private slots:
    // a window without a song folder applies no plan text with a key either.
    void aKeyInThePlanTextIsNotAppliedWithoutASong() {
        Song s;
        auto w = s.window(false);
        const QString plan = QStringLiteral("MGL 1\nCOMPOSITION \"Hill ") + kKey + QStringLiteral("\"\n");
        typePlan(*w, plan);
        const std::string before = mg::toJson(w->document()->comp()).dump();
        QVERIFY(!w->mglEditor()->applyPlan());
        QVERIFY2(w->mglEditor()->statusText().contains(QStringLiteral("access key")), qPrintable(w->mglEditor()->statusText()));
        QCOMPARE(mg::toJson(w->document()->comp()).dump(), before);
        QCOMPARE(w->mglEditor()->planText(), plan);
    }

    // a key typed into the plan text is stored neither by typing nor by Save draft nor by Apply; without it all is kept again.
    void aKeyInThePlanTextStaysInTheWindow() {
        Song s;
        s.make(kMain, kIdea);
        auto w = s.window();
        auto* editor = w->mglEditor();
        const QString plan = QStringLiteral("MGL 1\n# a remark\n");
        typePlan(*w, plan);
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(storedPlan(*w), plan);
        // Letter by letter: said at once with the letter that makes it a key, before any save.
        typePlan(*w, plan + QStringLiteral("# my words"));
        editor->textEdit()->moveCursor(QTextCursor::End);
        for (const QChar c : QString(kKey)) {
            editor->textEdit()->insertPlainText(QString(c));
            QCOMPARE(editor->planStateText().contains(kOnlyHere), mg::looksLikeKey(editor->planText().toStdString()));
        }
        QVERIFY2(editor->planStateText().contains(kOnlyHere) && !editor->planStateText().contains(kKey), qPrintable(editor->planStateText()));
        QVERIFY(!editor->saveDraft());
        QVERIFY2(editor->statusText().contains(QStringLiteral("access key")) && !editor->statusText().contains(kKey), qPrintable(editor->statusText()));
        QVERIFY(!editor->applyPlan());
        QVERIFY(editor->statusText().contains(QStringLiteral("access key")));
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(storedPlan(*w), plan + QStringLiteral("# my words") + kKey.left(14));  // the last draft without a key: up to 7 characters behind "sk-ant-" (spec edge case, MG-4498)
        QVERIFY(!w->switchBranchInteractive("idea"));  // the text would be lost
        typePlan(*w, plan + QStringLiteral("# my words"));
        QVERIFY(!editor->planStateText().contains(QStringLiteral("only in this window")));
        QVERIFY(w->document()->checkpointStage().ok());
        QCOMPARE(storedPlan(*w), plan + QStringLiteral("# my words"));
    }

    // what an earlier version stored with a key loses only the key: on the screen, and at the next checkpoint in the song.
    void anOldPlanTextAndBriefLoseOnlyTheKey() {
        Song s;
        s.make({}, {});
        const std::string key = kKey.toStdString();
        s.storeAsBefore({{"mgl.source", "MGL 1\n# use " + key + " later\n"}, {composer::kBriefDraftKey, composer::canonicalBriefText(brief("a slow song\n" + key))}});
        auto w = s.window();
        QCOMPARE(w->mglEditor()->planText(), QStringLiteral("MGL 1\n# use [secret] later\n"));
        QCOMPARE(shown(*w), std::string("a slow song\n[secret]"));
        QVERIFY(w->document()->checkpointStage().ok());
        const auto newest = w->document()->workspaceService()->latestCheckpoint("main");
        QVERIFY(newest.ok() && newest.value() && newest.value()->draft);
        QVERIFY(newest.value()->draft->find("sk-ant") == std::string::npos && newest.value()->draft->find("a slow song") != std::string::npos);
        QCOMPARE(storedPlan(*w), QStringLiteral("MGL 1\n# use [secret] later\n"));
    }
};

MG_QTEST_MAIN(test_mg5023_key_in_plan_text, TestMg5023KeyInPlanText)
#include "test_mg5023_key_in_plan_text.moc"
