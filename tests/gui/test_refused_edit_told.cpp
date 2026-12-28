// MG-3934: in a song folder a refused edit is told, and no waiting edit is lost silently (offscreen, main window, real
// folder, the studio's real delay of 500 ms). A locked edit is refused where it was made and costs no valid edit; edits that the
// folder takes back are named in exactly one notice; a failed save keeps its edits; an edit made beside a change without
// effect is stored.
#include "mg_test_main.h"
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "harmony_lane_panel.h"
#include "mainwindow.h"
#include "midigenesis/arrange/harmony_lane.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr Tick kBar = 1920;

std::string dump(const Composition& c) { return toJson(c).dump(); }

// Two sections of two bars, one chord and four notes in each bar.
Composition song(bool lockSecondSection) {
    Composition c;
    c.title = "Told";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 16; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, 60 + i % 5, 80});
    c.tracks.push_back(t);
    for (int b = 0; b < 4; ++b) {
        ChordEvent e;
        e.start = b * kBar;
        e.duration = kBar;
        e.symbol = "C";
        e.pitchClasses = {0, 4, 7};
        c.chords.push_back(e);
    }
    c.sections = {{"Verse", "verse", 0, 2, 0.5, 0.5, false}, {"Chorus", "chorus", 2, 2, 0.5, 0.5, lockSecondSection}};
    return c;
}

MainWindow::Options options(QTemporaryDir& d, bool folder = true) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = "studio2";  // the shell with the harmony lane and the list of notices
    if (folder) o.workspaceDir = d.filePath("told.mgworkspace");
    return o;
}

// Another program's own connection to the same folder.
struct OtherWriter {
    std::unique_ptr<ws::WorkspaceStore> store;
    std::optional<ws::WorkspaceService> service;
    explicit OtherWriter(const QString& dir) {
        auto s = ws::SqliteWorkspaceStore::open((dir + "/" + ws::kDatabaseFileName).toStdString(), ws::SqliteOptions{});
        if (!s.ok()) return;
        store = std::move(s).take();
        auto v = ws::WorkspaceService::open(*store);
        if (v.ok()) service.emplace(std::move(v).take());
    }
    bool changeTitle(const std::string& title) {
        if (!service) return false;
        auto b = ws::DocumentBridge::attach(*service);
        if (!b.ok()) return false;
        Composition c = b->score();
        c.title = title;
        return b->edit(c, "other writer").ok();
    }
    std::size_t versions() {
        auto h = service->history("main", ws::kMaxHistoryLimit);
        return h.ok() ? h->size() : 0;
    }
    Composition head() { return service->snapshot("main")->envelope.score; }
};

Status move(StudioDocument* doc, std::size_t note, int by) {
    const bool ok = doc->apply(QStringLiteral("Move note %1").arg(note), [&](Composition& c) {
        c.tracks.front().notes[note].pitch += by;
        return okStatus();
    });
    return ok ? okStatus() : Status::fail("test.edit", "refused");
}

// The notices whose text holds `part`; each counts as often as it was shown.
std::uint64_t noticesWith(MainWindow& w, const char* part) {
    std::uint64_t n = 0;
    for (const auto& notice : w.studioShell()->notifications()->center().notices())
        if (notice.title.find(part) != std::string::npos) n += notice.count;
    return n;
}

QString changeChord(MainWindow& w, int chord, const QString& symbol) {
    auto* lane = w.findChild<HarmonyLanePanel*>();
    if (!lane) return "no harmony lane";
    auto* list = lane->findChild<QListWidget*>("harmonyLaneList");
    for (int r = 0; r < list->count(); ++r)
        if (list->item(r)->data(Qt::UserRole).toInt() == 0 && list->item(r)->data(Qt::UserRole + 1).toInt() == chord) list->setCurrentRow(r);
    auto* edit = lane->findChild<QLineEdit*>("harmonySymbol");
    edit->selectAll();
    QTest::keyClicks(edit, symbol);
    if (!lane->preview()) return "no preview: " + lane->statusText();
    lane->commit();
    return lane->statusText();
}

// Sets a key change to D major at a bar (1-based) in the harmony lane; the text of the lane afterwards.
QString changeKey(MainWindow& w, int bar) {
    auto* lane = w.findChild<HarmonyLanePanel*>();
    if (!lane) return "no harmony lane";
    auto* kind = lane->findChild<QComboBox*>("harmonyEditKind");
    kind->setCurrentIndex(kind->findData(static_cast<int>(arrange::HarmonyEditKind::SetKeyChange)));
    lane->findChild<QSpinBox*>("harmonyBar")->setValue(bar);
    lane->findChild<QComboBox*>("harmonyKeyTonic")->setCurrentIndex(2);
    if (!lane->preview()) return "no preview: " + lane->statusText();
    lane->commit();
    return lane->statusText();
}

// Answers the question box of the window with the named button while it is open; counts the boxes and keeps their text.
struct BoxAnswer {
    QTimer timer;
    int boxes = 0;
    QString text;
    explicit BoxAnswer(bool change) {
        QObject::connect(&timer, &QTimer::timeout, &timer, [this, change] {
            for (QWidget* top : QApplication::topLevelWidgets()) {
                auto* box = qobject_cast<QMessageBox*>(top);
                if (!box || box->objectName() != "lockWarningBox" || !box->isVisible()) continue;
                ++boxes;
                text = box->text();
                if (change) box->findChild<QPushButton*>("lockWarningChange")->click();
                else box->defaultButton()->click();
                return;
            }
        });
        timer.start(10);
    }
};

}  // namespace

class TestRefusedEditTold : public QObject {
    Q_OBJECT
private slots:
    void lockedChordAndValidNote();
    void changedKeyOverLocks();
    void anotherWriterBehindTheQuestion();
    void anotherWriterTakesEditsBack_data();
    void anotherWriterTakesEditsBack();
    void readOnlyFolderSaysSo();
    void undoRefusedByTheFolder();
    void undoOverALockedNoteTold();
    void restoreOverALockedNoteTold();  // MG-4688 T015: the user path through a restore from history  // MG-4688
    void failedSaveKeepsEdits();
    void closingWhileEditsAreRefused();
    void realEditBesideNoChange();
};

void TestRefusedEditTold::lockedChordAndValidNote() {
    QTemporaryDir dir, classicDir;
    const auto o = options(dir);
    QString told;
    Composition expected;
    {
        MainWindow w(o);
        w.show();
        auto* doc = w.document();
        QVERIFY(doc->apply("seed", [](Composition& c) { c = song(true); return okStatus(); }));
        QVERIFY(doc->flushAutosave());
        OtherWriter reader(o.workspaceDir);
        const std::size_t versions = reader.versions();

        QVERIFY(move(doc, 0, 1).ok());  // waits; the refused edit after it must not cost it
        told = changeChord(w, 2, "Dm");
        QVERIFY2(told.startsWith("Not committed: ") && told.contains("Chorus"), qPrintable(told));
        QCOMPARE(QString::fromStdString(doc->comp().chords[2].symbol), QString("C"));
        QVERIFY(move(doc, 1, 2).ok());
        expected = doc->comp();
        QVERIFY(doc->hasPendingEdits());  // the real delay is at work
        QTRY_VERIFY_WITH_TIMEOUT(!doc->hasPendingEdits(), 10000);
        QCOMPARE(reader.versions(), versions + 2);
        QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));
        QVERIFY(w.close());
    }
    OtherWriter reader(o.workspaceDir);
    QCOMPARE(dump(reader.head()), dump(expected));

    // The same change in a classic song is refused with the same words.
    MainWindow classic(options(classicDir, false));
    classic.show();
    classic.document()->setComposition(song(true), "load");
    QCOMPARE(changeChord(classic, 2, "Dm"), told);
}

// MG-2213 re-check, G1 and G4: a key change over locks in a song folder, made in the window, with good edits in the same wait.
void TestRefusedEditTold::changedKeyOverLocks() {
    // A locked section forbids it: refused at once by name, nobody is asked, and both notes are stored.
    {
        QTemporaryDir dir;
        const auto o = options(dir);
        Composition expected;
        {
            MainWindow w(o);
            w.show();
            auto* doc = w.document();
            QVERIFY(doc->apply("seed", [](Composition& c) { c = song(true); return okStatus(); }));
            QVERIFY(doc->flushAutosave());
            OtherWriter reader(o.workspaceDir);
            const std::size_t versions = reader.versions();
            BoxAnswer yes(true);
            QVERIFY(move(doc, 0, 1).ok());
            const QString told = changeKey(w, 2);
            QVERIFY2(told.startsWith("Not committed: ") && told.contains("Chorus"), qPrintable(told));
            QVERIFY(doc->comp().keyChanges.empty());
            QVERIFY(move(doc, 1, 2).ok());
            QVERIFY(doc->hasPendingEdits());
            expected = doc->comp();
            QTRY_VERIFY_WITH_TIMEOUT(!doc->hasPendingEdits(), 10000);
            QCOMPARE(yes.boxes, 0);
            QCOMPARE(reader.versions(), versions + 2);
            QCOMPARE(dump(doc->comp()), dump(expected));
            QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));
            QVERIFY(w.close());
        }
        OtherWriter reader(o.workspaceDir);
        QCOMPARE(dump(reader.head()), dump(expected));
    }
    // Only a locked track is reached: the window asks. Cancel changes nothing; "Change anyway" is a stored version.
    for (const bool change : {false, true}) {
        QTemporaryDir dir;
        const auto o = options(dir);
        Composition expected;
        {
            MainWindow w(o);
            w.show();
            auto* doc = w.document();
            QVERIFY(doc->apply("seed", [](Composition& c) {
                c = song(false);
                Track bass = c.tracks.front();
                bass.id = c.allocateId();
                bass.name = "Bass";
                bass.channel = 1;
                bass.locked = true;
                for (auto& n : bass.notes) n.id = c.allocateId();
                c.tracks.push_back(bass);
                return okStatus();
            }));
            QVERIFY(doc->flushAutosave());
            OtherWriter reader(o.workspaceDir);
            const std::size_t versions = reader.versions();
            BoxAnswer answer(change);
            QVERIFY(move(doc, 0, 1).ok());
            const QString told = changeKey(w, 2);
            QCOMPARE(answer.boxes, 1);
            QVERIFY2(answer.text.contains("track \"Bass\""), qPrintable(answer.text));
            QCOMPARE(told.contains("Cancelled"), !change);
            QCOMPARE(doc->comp().keyChanges.size(), std::size_t(change ? 1 : 0));
            QVERIFY(move(doc, 1, 2).ok());
            expected = doc->comp();
            QTRY_VERIFY_WITH_TIMEOUT(!doc->hasPendingEdits(), 10000);
            QCOMPARE(reader.versions(), versions + (change ? 3 : 2));
            QCOMPARE(dump(doc->comp()), dump(expected));
            QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));
            QVERIFY(w.close());
        }
        OtherWriter reader(o.workspaceDir);
        QCOMPARE(dump(reader.head()), dump(expected));
    }
}

// MG-4077: another program changes the song while the window asks, and the studio shows it before the answer.
void TestRefusedEditTold::anotherWriterBehindTheQuestion() {
    QTemporaryDir dir;
    const auto o = options(dir);
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) {
        c = song(false);
        c.tracks.front().locked = true;
        return okStatus();
    }));
    QVERIFY(doc->flushAutosave());
    OtherWriter other(o.workspaceDir);
    std::size_t versions = 0;
    QTimer::singleShot(0, &w, [&] {  // runs in the event loop of the question
        if (other.changeTitle("Theirs") && doc->followCommittedHead()) versions = other.versions();
    });
    BoxAnswer yes(true);
    yes.timer.setInterval(200);
    const QString told = changeKey(w, 2);
    QCOMPARE(yes.boxes, 1);
    QVERIFY(versions > 0);
    QVERIFY2(told.contains("while you were asked"), qPrintable(told));
    QCOMPARE(doc->comp().title, std::string("Theirs"));
    QVERIFY(doc->comp().keyChanges.empty());
    QVERIFY(doc->flushAutosave());
    QCOMPARE(other.versions(), versions);
    QCOMPARE(dump(other.head()), dump(doc->comp()));
    QVERIFY(w.close());
}

// MG-4132 (specs/3934-mg-3934-folder-refused-edit-told/amendments/001.md and 002.md): only the delay takes them all back. Undo
// as the first click takes back the last one, and the next Undo the other. After Redo, an action or Retry save they stay in the
// window, the words name them, and Undo takes them out with the one notice.
void TestRefusedEditTold::anotherWriterTakesEditsBack_data() {
    QTest::addColumn<QString>("how");
    for (const char* how : {"delay", "undo", "redo", "action", "retry"}) QTest::newRow(how) << how;
}

void TestRefusedEditTold::anotherWriterTakesEditsBack() {
    QFETCH(QString, how);
    QTemporaryDir dir;
    const auto o = options(dir);
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
    QVERIFY(move(doc, 5, 1).ok());
    QVERIFY(doc->flushAutosave());
    if (how == "redo") doc->undo();
    OtherWriter other(o.workspaceDir);

    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc->workspaceService()->store());
    QVERIFY(sql);
    if (how == "retry") {  // a failed save leaves both edits waiting without a delay
        sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
            if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
            return std::nullopt;
        });
    }
    QVERIFY(move(doc, 0, 1).ok());
    QVERIFY(move(doc, 1, 1).ok());
    if (how == "retry") {
        QVERIFY(!doc->flushAutosave());
        sql->setStatementHookForTest({});
    }
    QVERIFY(doc->hasPendingEdits());
    QVERIFY(other.changeTitle("Theirs"));
    const std::size_t versions = other.versions();
    const std::string theirs = dump(other.head());

    std::uint64_t notices = 1;
    const char* text = "Taken back: Move note 0; Move note 1. Reason: the song was changed elsewhere.";
    if (how == "undo") {
        doc->undo();
        const QString said = w.statusBar()->currentMessage();
        QVERIFY2(said.startsWith("Taken back: Move note 1. ") && said.contains("(Move note 0)") && said.contains("Undo takes them out"), qPrintable(said));
        QVERIFY(doc->hasPendingEdits());
        QCOMPARE(doc->comp().tracks.front().notes[1].pitch, other.head().tracks.front().notes[1].pitch);
        QVERIFY(doc->comp().tracks.front().notes[0].pitch != other.head().tracks.front().notes[0].pitch);
        QCOMPARE(other.versions(), versions);
        QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(1));
        QCOMPARE(doc->saveBadge().state, ws::BadgeState::Failed);
        doc->undo();
        notices = 2;  // each edit that is taken back is named exactly once
        text = "Taken back: Move note 0. Reason: the song was changed elsewhere.";
    }
    if (how == "redo" || how == "action" || how == "retry") {
        const std::string edited = dump(doc->comp());
        QString said;
        if (how == "action") QVERIFY(!doc->flushAutosave(&said));
        if (how == "redo") doc->redo();
        if (how == "retry") w.retrySaveAction()->trigger();
        if (how != "action") said = w.statusBar()->currentMessage();
        QVERIFY2(said.contains("(Move note 0; Move note 1)") && said.contains("Undo takes them out"), qPrintable(said));
        QVERIFY(doc->hasPendingEdits());
        QCOMPARE(dump(doc->comp()), edited);
        QCOMPARE(other.versions(), versions);
        QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));
        QCOMPARE(doc->saveBadge().state, ws::BadgeState::Failed);
        doc->undo();
    }
    QTRY_VERIFY_WITH_TIMEOUT(!doc->hasPendingEdits(), 10000);

    QTRY_COMPARE(noticesWith(w, text), std::uint64_t(1));
    QCOMPARE(noticesWith(w, "Taken back"), notices);
    QCOMPARE(w.statusBar()->currentMessage(), QString(text));
    QCOMPARE(dump(doc->comp()), theirs);     // the other writer's song, and nothing undone in it
    QCOMPARE(other.versions(), versions);
    QVERIFY(doc->saveBadge().state != ws::BadgeState::Failed);  // nothing waits any more
    QVERIFY(move(doc, 2, 1).ok());
    QVERIFY(doc->flushAutosave());
    QVERIFY(doc->saveBadge().state != ws::BadgeState::Failed);
    QCOMPARE(other.versions(), versions + 1);
}

void TestRefusedEditTold::readOnlyFolderSaysSo() {
    QTemporaryDir dir;
    const auto o = options(dir);
    MainWindow first(o);
    first.show();
    QVERIFY(first.document()->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
    QVERIFY(first.document()->flushAutosave());
    auto o2 = o;
    o2.settingsFile = dir.filePath("settings2.ini");
    o2.journalPath = dir.filePath("recovery2.mgj");
    o2.libraryPath = dir.filePath("library2.sqlite");
    MainWindow second(o2);  // the first window holds the folder
    second.show();
    QVERIFY(second.document()->workspaceReadOnly());
    const std::string before = dump(second.document()->comp());
    (void)move(second.document(), 0, 1);
    QTRY_COMPARE_WITH_TIMEOUT(noticesWith(second, "Taken back: Move note 0. Reason: the song folder is open for reading only."),
                              std::uint64_t(1), 10000);
    QCOMPARE(noticesWith(second, "Taken back"), std::uint64_t(1));
    QCOMPARE(dump(second.document()->comp()), before);
    QVERIFY(second.document()->saveBadge().state != ws::BadgeState::Failed);
}

void TestRefusedEditTold::undoRefusedByTheFolder() {
    QTemporaryDir dir;
    const auto o = options(dir);
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
    QVERIFY(move(doc, 0, 1).ok());
    QVERIFY(doc->flushAutosave());
    OtherWriter other(o.workspaceDir);
    QVERIFY(other.changeTitle("Theirs"));
    doc->undo();
    QCOMPARE(noticesWith(w, "Nothing was undone: the song was changed elsewhere."), std::uint64_t(1));
    QCOMPARE(dump(doc->comp()), dump(other.head()));
    QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));

    QVERIFY(move(doc, 0, 1).ok());
    doc->undo();
    QVERIFY(doc->canRedo());
    QVERIFY(other.changeTitle("Theirs again"));
    doc->redo();
    QCOMPARE(noticesWith(w, "Nothing was redone: the song was changed elsewhere."), std::uint64_t(1));
    QCOMPARE(dump(doc->comp()), dump(other.head()));
}

// MG-4688: an undo whose target would change a note locked now is refused; the person reads "Nothing was undone:" and
// the locked note, and nothing changes.
void TestRefusedEditTold::undoOverALockedNoteTold() {
    QTemporaryDir dir;
    const auto o = options(dir);
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
    QVERIFY(doc->apply("lock", [](Composition& c) { c.tracks[0].notes[1].locked = true; return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    QVERIFY(doc->workspaceService());
    const auto head = doc->workspaceService()->snapshot("main");
    QVERIFY(head.ok());
    const QString lockedVersion = QString::fromStdString(head.value().revision.id.str());
    QVERIFY(doc->apply("unlock", [](Composition& c) { c.tracks[0].notes[1].locked = false; return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    QVERIFY(doc->apply("move", [](Composition& c) { c.tracks[0].notes[1].pitch += 5; return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    QString error;
    QVERIFY2(doc->restoreVersion(lockedVersion, &error), qPrintable(error));  // N locked again, as it was
    QVERIFY(!doc->comp().tracks.empty() && doc->comp().tracks[0].notes.size() > 1);
    QVERIFY(doc->comp().tracks[0].notes[1].locked);
    const std::string before = dump(doc->comp());
    QSignalSpy refused(doc, &StudioDocument::undoRefused);
    doc->undo();  // the undo target has N unlocked and moved
    QCOMPARE(refused.count(), 1);
    const QString text = refused.last().at(0).toString();
    QVERIFY2(text.contains(QStringLiteral("Nothing was undone:")) && text.contains(QStringLiteral("going back would change locked material")),
             qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("note")), qPrintable(text));
    QCOMPARE(dump(doc->comp()), before);
}

void TestRefusedEditTold::failedSaveKeepsEdits() {
    QTemporaryDir dir;
    const auto o = options(dir);
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    OtherWriter reader(o.workspaceDir);
    const std::size_t versions = reader.versions();
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "database or disk is full"};
        return std::nullopt;
    });
    QVERIFY(move(doc, 0, 1).ok());
    QVERIFY(move(doc, 1, 1).ok());
    const std::string edited = dump(doc->comp());
    QVERIFY(!doc->flushAutosave());
    QCOMPARE(doc->saveBadge().state, ws::BadgeState::Failed);
    QVERIFY(doc->hasPendingEdits());
    QCOMPARE(dump(doc->comp()), edited);
    QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));
    sql->setStatementHookForTest({});
    w.retrySaveAction()->trigger();
    QTRY_VERIFY_WITH_TIMEOUT(!doc->hasPendingEdits(), 10000);
    QCOMPARE(reader.versions(), versions + 2);
    QCOMPARE(dump(reader.head()), edited);
    QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));
}

void TestRefusedEditTold::closingWhileEditsAreRefused() {
    QTemporaryDir dir;
    const auto o = options(dir);
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    int asked = 0;
    w.setCloseDecider([&] { ++asked; return 2; });
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    OtherWriter other(o.workspaceDir);
    QVERIFY(move(doc, 0, 1).ok());
    QVERIFY(other.changeTitle("Theirs"));
    QVERIFY(!w.close());
    QVERIFY(w.isVisible());
    QCOMPARE(asked, 0);  // there is nothing to save again, so nothing to ask
    QCOMPARE(noticesWith(w, "Taken back: Move note 0. Reason: the song was changed elsewhere. The window stays open"), std::uint64_t(1));
    QCOMPARE(dump(doc->comp()), dump(other.head()));
    QVERIFY(w.close());
}

void TestRefusedEditTold::realEditBesideNoChange() {
    QTemporaryDir dir;
    const auto o = options(dir);
    Composition expected;
    {
        MainWindow w(o);
        w.show();
        auto* doc = w.document();
        QVERIFY(doc->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
        QVERIFY(doc->flushAutosave());
        OtherWriter reader(o.workspaceDir);
        const std::size_t versions = reader.versions();
        // The badge says "Saving" as soon as the writer thread has the change; its answer comes with a later event, so
        // an edit made in this very signal is always made while the store is in progress.
        bool made = false, madeOk = false;
        connect(doc, &StudioDocument::saveStateChanged, &w, [&] {
            if (made || doc->saveBadge().state != ws::BadgeState::Saving) return;
            made = true;
            madeOk = move(doc, 3, 2).ok();
        });
        QVERIFY(doc->apply("Drop note", [](Composition&) { return okStatus(); }));
        QTRY_VERIFY_WITH_TIMEOUT(made, 10000);
        QVERIFY(madeOk);
        expected = doc->comp();
        QTRY_VERIFY_WITH_TIMEOUT(!doc->hasPendingEdits(), 10000);
        QCOMPARE(dump(doc->comp()), dump(expected));
        QCOMPARE(reader.versions(), versions + 1);
        QCOMPARE(noticesWith(w, "Taken back"), std::uint64_t(0));
        QVERIFY(w.close());
    }
    OtherWriter reader(o.workspaceDir);
    QCOMPARE(dump(reader.head()), dump(expected));
}

// MG-4688 T015 (user path): the person locks a note after moving it, then restores the version from before the move. The
// restore is refused with the sentence the history view shows, nothing is stored, and the song stays as it is.
void TestRefusedEditTold::restoreOverALockedNoteTold() {
    QTemporaryDir dir;
    MainWindow w(options(dir));
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song(false); return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    QVERIFY(doc->workspaceService());
    const QString seeded = QString::fromStdString(doc->workspaceService()->snapshot("main").value().revision.id.str());
    QVERIFY(doc->apply("move", [](Composition& c) { c.tracks[0].notes[1].pitch += 5; return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    QVERIFY(doc->apply("lock", [](Composition& c) { c.tracks[0].notes[1].locked = true; return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    const std::string before = dump(doc->comp());
    const std::size_t versions = doc->workspaceService()->history("main", 1000).value().size();
    QString error;
    QVERIFY(!doc->restoreVersion(seeded, &error));
    QVERIFY2(error.contains(QStringLiteral("going back would change locked material")) && error.contains(QStringLiteral("unlock it first")),
             qPrintable(error));
    QCOMPARE(dump(doc->comp()), before);
    QCOMPARE(doc->workspaceService()->history("main", 1000).value().size(), versions);  // nothing was stored
}

MG_QTEST_MAIN(test_refused_edit_told, TestRefusedEditTold)
#include "test_refused_edit_told.moc"
