// MG-4469 the MGL editor shows the plan text of the song and branch in the window: real song folders in a temporary
// directory, the studio window, the texts read back from the song file by an independent read-only connection.
// Offline; no model. Each slot is one registered test (backlog.mg_4469.*).
#include "mg_test_main.h"
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>
#include <utility>

#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kKey = "mgl.source";
QString plan(const QString& title) {
    return QStringLiteral("MGL 1\nCOMPOSITION \"%1\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
                          "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n")
        .arg(title);
}
MainWindow::Options opts(QTemporaryDir& d, const QString& song = {}) {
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
// A song with the branches main, slow and empty; the first two have a plan text. Made and closed by a window, so the next open asks nothing.
void makeSong(const QString& dir) {
    QTemporaryDir d;
    MainWindow w(opts(d, dir));
    StudioDocument& doc = *w.document();
    QVERIFY(doc.attached());
    Composition c;
    c.title = "Branches";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = 60;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    QVERIFY(doc.setComposition(c, "seed"));
    QString why;
    QVERIFY2(doc.flushAutosave(&why), qPrintable(why));
    for (const char* name : {"slow", "empty"})
        QVERIFY(doc.workspaceService()->createBranch(name, ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QVERIFY(doc.saveDraft(kKey, plan("A")).ok());
    QVERIFY2(doc.switchBranch("slow", nullptr, &why), qPrintable(why));
    QVERIFY(doc.saveDraft(kKey, plan("B")).ok());
    QVERIFY2(doc.switchBranch("main", nullptr, &why), qPrintable(why));
    QVERIFY(w.close());
}
// What the song file holds for the branch; "(none)" without a plan text.
QString storedText(const QString& dir, const char* branch) {
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((dir + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return QStringLiteral("(not readable)");
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return QStringLiteral("(not readable)");
    auto b = ws::latestDrafts(svc.value(), branch);
    if (!b.ok()) return QStringLiteral("(not readable)");
    const auto text = b->get(kKey);
    return text ? QString::fromStdString(*text) : QStringLiteral("(none)");
}
std::size_t versions(StudioDocument& d) {
    auto g = d.workspaceService()->graph();
    return g.ok() ? g->size() : 0;
}
QLabel* asideLine(MainWindow& w) { return w.mglEditor()->findChild<QLabel*>("mglAside"); }
QPushButton* asideButton(MainWindow& w) { return w.mglEditor()->findChild<QPushButton*>("mglAsideUse"); }
bool offered(MainWindow& w, const QString& part) {
    return !asideLine(w)->isHidden() && !asideButton(w)->isHidden() && asideLine(w)->text().contains(part);
}
bool nothingOffered(MainWindow& w) { return asideLine(w)->isHidden() && asideButton(w)->isHidden(); }
void typeAtEnd(MainWindow& w, const QString& text) {
    w.mglEditor()->textEdit()->moveCursor(QTextCursor::End);
    QTest::keyClicks(w.mglEditor()->textEdit(), text);
}
}  // namespace

class TestMglFollowsBranch : public QObject {
    Q_OBJECT
private slots:
    void init() { song_ = std::make_unique<QTemporaryDir>(); }
    void eachBranchItsText();
    void showingWritesNothing();
    void textBeforeTheChange();
    void applyNeedsANewCheck();
    void sameBranchNotRefilled();
    void textWithoutASong();
    void textInAReadOnlySong();
    void textThatIsTooLarge();
    void sessionTakesThisBranch();

private:
    std::unique_ptr<QTemporaryDir> song_;
    QString dir() const { return song_->filePath("song.mgworkspace"); }
};

void TestMglFollowsBranch::eachBranchItsText() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d, dir()));
    auto* ed = w.mglEditor();
    QCOMPARE(ed->planText(), plan("A"));  // shown at opening
    QVERIFY(w.switchBranchInteractive("slow"));
    QCOMPARE(ed->planText(), plan("B"));
    typeAtEnd(w, "#");
    QVERIFY(w.switchBranchInteractive("main"));
    QCOMPARE(ed->planText(), plan("A"));
    QCOMPARE(storedText(dir(), "slow"), plan("B") + "#");
    QCOMPARE(storedText(dir(), "main"), plan("A"));
    QVERIFY(w.switchBranchInteractive("empty"));
    QVERIFY(ed->planText().isEmpty());
    QVERIFY(ed->statusText().contains("No plan checked yet"));
    typeAtEnd(w, "x");  // one letter on a branch without a text
    QVERIFY(w.switchBranchInteractive("slow"));
    QCOMPARE(ed->planText(), plan("B") + "#");
    QCOMPARE(storedText(dir(), "empty"), QStringLiteral("x"));
    QVERIFY(nothingOffered(w));
}

void TestMglFollowsBranch::showingWritesNothing() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d, dir()));
    StudioDocument& doc = *w.document();
    const auto before = versions(doc);
    for (const char* branch : {"slow", "empty", "main"}) {
        QVERIFY(w.switchBranchInteractive(branch));
        QVERIFY2(!doc.hasPendingEdits(), branch);
        QCOMPARE(doc.draft(kKey).has_value(), qstrcmp(branch, "empty") != 0);  // not even an empty text is noted for the next save
    }
    QCOMPARE(versions(doc), before);
    QCOMPARE(storedText(dir(), "main"), plan("A"));
    QCOMPARE(storedText(dir(), "slow"), plan("B"));
    QCOMPARE(storedText(dir(), "empty"), QStringLiteral("(none)"));
}

void TestMglFollowsBranch::textBeforeTheChange() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d, dir()));
    StudioDocument& doc = *w.document();
    typeAtEnd(w, "// new");
    QVERIFY(w.switchBranchInteractive("slow"));  // at once, before any background save
    QCOMPARE(storedText(dir(), "main"), plan("A") + "// new");
    QVERIFY(w.switchBranchInteractive("main"));
    QCOMPARE(w.mglEditor()->planText(), plan("A") + "// new");

    // A change that is refused leaves the editor alone: another writer moved main, so the pending edit can't be stored.
    QVERIFY(doc.setAutosaveOptions(ws::AutosaveOptions{500, 2000}).ok());
    QVERIFY(doc.apply("pending", [](Composition& c) {
        c.tracks[0].notes[0].pitch = 72;
        return okStatus();
    }));
    {
        auto other = ws::DocumentBridge::attach(*doc.workspaceService()).take();
        Composition c = other.score();
        c.tracks[0].notes[0].pitch = 48;
        QVERIFY(other.edit(c, "elsewhere").ok());
    }
    typeAtEnd(w, " more");
    const QString typed = w.mglEditor()->planText();
    const int caret = w.mglEditor()->textEdit()->textCursor().position();
    QVERIFY(!w.switchBranchInteractive("slow"));
    QCOMPARE(doc.activeBranch(), QStringLiteral("main"));
    QCOMPARE(w.mglEditor()->planText(), typed);
    QCOMPARE(w.mglEditor()->textEdit()->textCursor().position(), caret);
    QVERIFY(nothingOffered(w));
}

void TestMglFollowsBranch::applyNeedsANewCheck() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d, dir()));
    auto* ed = w.mglEditor();
    typeAtEnd(w, "// tail");  // something for the editor's Undo
    QVERIFY(ed->previewPlan());
    QVERIFY(!ed->applyPlan());  // music without a plan: the first press asks
    QVERIFY(ed->confirmationPending());
    const auto before = versions(*w.document());
    QVERIFY(w.switchBranchInteractive("slow"));
    QVERIFY(!ed->confirmationPending());
    QVERIFY(!ed->hasCurrentPreview());
    QVERIFY(!ed->applyButton()->isEnabled());
    QVERIFY(ed->diagnostics().empty());
    QCOMPARE(ed->diagnosticsList()->count(), 0);
    QVERIFY(ed->previewView()->toPlainText().isEmpty());
    ed->applyButton()->click();
    QVERIFY(!ed->applyPlan());  // no dry run of this text yet
    QCOMPARE(versions(*w.document()), before);
    ed->textEdit()->undo();
    QCOMPARE(ed->planText(), plan("B"));
}

void TestMglFollowsBranch::sameBranchNotRefilled() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d, dir()));
    StudioDocument& doc = *w.document();
    auto* text = w.mglEditor()->textEdit();
    text->moveCursor(QTextCursor::Start);
    QTest::keyClicks(text, "// ");
    const QString typed = w.mglEditor()->planText();
    const int caret = text->textCursor().position();
    QVERIFY(caret > 0 && text->document()->isUndoAvailable());
    QVERIFY(doc.apply("edit", [](Composition& c) {
        c.tracks[0].notes[0].pitch = 72;
        return okStatus();
    }));
    QString why;
    QVERIFY2(doc.flushAutosave(&why), qPrintable(why));
    QVERIFY(doc.checkpointStage().ok());
    QCOMPARE(w.mglEditor()->planText(), typed);
    QCOMPARE(text->textCursor().position(), caret);
    QVERIFY(text->document()->isUndoAvailable());
    text->undo();
    QCOMPARE(w.mglEditor()->planText(), plan("A"));
}

void TestMglFollowsBranch::textWithoutASong() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d));
    auto* ed = w.mglEditor();
    QVERIFY(!w.document()->attached());
    typeAtEnd(w, "typed before the song");
    const QString typed = ed->planText();
    QVERIFY(w.openSongWorkspace(dir(), QString()).ok());
    QCOMPARE(ed->planText(), plan("A"));
    QVERIFY2(offered(w, "Not in this song: \"typed before the song\""), qPrintable(asideLine(w)->text()));
    QCOMPARE(asideLine(w)->textFormat(), Qt::PlainText);
    QVERIFY(!asideButton(w)->accessibleName().isEmpty() && !asideButton(w)->accessibleDescription().isEmpty());
    QVERIFY(asideButton(w)->focusPolicy() & Qt::TabFocus);
    QCOMPARE(w.document()->draft(kKey), std::optional<QString>(plan("A")));  // nothing of it goes into the song by itself
    QVERIFY(w.switchBranchInteractive("empty"));
    QVERIFY(ed->planText().isEmpty() && nothingOffered(w));  // not here either: it is offered where the song was opened
    QVERIFY(w.switchBranchInteractive("main"));
    QCOMPARE(storedText(dir(), "main"), plan("A"));
    asideButton(w)->click();
    QCOMPARE(ed->planText(), typed);
    QVERIFY2(offered(w, "MGL 1 COMPOSITION \"A\""), qPrintable(asideLine(w)->text()));  // line breaks as spaces
    QVERIFY(w.switchBranchInteractive("slow"));
    QCOMPARE(storedText(dir(), "main"), typed);
    QVERIFY(w.switchBranchInteractive("main"));
    QVERIFY(offered(w, "COMPOSITION \"A\""));
    asideButton(w)->click();  // and back
    QCOMPARE(ed->planText(), plan("A"));
    QVERIFY(offered(w, "typed before the song"));
}

void TestMglFollowsBranch::textInAReadOnlySong() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    StudioDocument owner;
    QVERIFY(owner.attachWorkspace(dir()).ok());
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(w.openSongWorkspace(dir(), QString()).ok());
    QVERIFY(w.document()->workspaceReadOnly());
    QCOMPARE(w.mglEditor()->planText(), plan("A"));
    typeAtEnd(w, "// mine");
    QVERIFY(w.switchBranchInteractive("slow"));
    QCOMPARE(w.mglEditor()->planText(), plan("B"));
    QVERIFY(nothingOffered(w));  // it belongs to main
    QVERIFY(w.switchBranchInteractive("main"));
    QCOMPARE(w.mglEditor()->planText(), plan("A"));
    QVERIFY(offered(w, "COMPOSITION"));
    asideButton(w)->click();
    QCOMPARE(w.mglEditor()->planText(), plan("A") + "// mine");
    QCOMPARE(storedText(dir(), "main"), plan("A"));
}

void TestMglFollowsBranch::textThatIsTooLarge() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d, dir()));
    const QString large = QStringLiteral("// large\n") + (QStringLiteral("// ") + QString(1000, QLatin1Char('x')) + QLatin1Char('\n')).repeated(1100);
    QVERIFY(large.size() > 1024 * 1024);
    w.mglEditor()->setPlanText(large);
    QVERIFY(w.switchBranchInteractive("slow"));
    QCOMPARE(w.mglEditor()->planText(), plan("B"));
    QVERIFY(w.switchBranchInteractive("main"));
    QCOMPARE(w.mglEditor()->planText(), plan("A"));  // what the song has
    QVERIFY(offered(w, "// large"));
    QVERIFY(asideLine(w)->text().size() < 400);
}

void TestMglFollowsBranch::sessionTakesThisBranch() {
    makeSong(dir());
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    MainWindow w(opts(d, dir()));
    ComposerSessionPanel* session = w.composerSession();
    QVERIFY(session);
    for (const auto& [branch, title] : {std::pair{"main", "A"}, std::pair{"slow", "B"}}) {
        if (w.document()->activeBranch() != QLatin1String(branch)) QVERIFY(w.switchBranchInteractive(branch));
        QVERIFY2(session->startFromPlan(), branch);  // offline: the provider box is not ticked
        QVERIFY(QTest::qWaitFor([&] { return !session->isRunning(); }, 60000));
        QVERIFY2(session->state() && session->state()->current(), branch);
        QCOMPARE(QString::fromStdString(session->state()->current()->project.plan.title.value_or("")), QString::fromLatin1(title));
    }
}

MG_QTEST_MAIN(test_mgl_follows_branch, TestMglFollowsBranch)
#include "test_mgl_follows_branch.moc"
