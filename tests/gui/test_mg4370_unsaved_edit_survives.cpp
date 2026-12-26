// MG-4370 (offscreen, the studio window over song folders in a temporary directory): an edit that the song refused or
// could not store is offered again after the end of the Windows session or a crash.
// The person's way: the window with launch()'s options (it asks questions), Windows' own end-of-session signal, and the
// message boxes answered by a timer through their buttons. "Crash" = the window goes away without its close sequence.
// Another writer = a second bridge on the same song. A full disk = every statement of the window's store fails.
// Oracles: the notes the window showed, the versions in the song file read by a second store, the folder "kept-edits".
// Nothing is contacted.
#include "mg_test_main.h"
#include <functional>
#include <memory>
#include <optional>
#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kRecover = QStringLiteral("Recover song");
const QString kOffer = QStringLiteral("Edits that were not saved");
const QString kDiscard = QStringLiteral("Discard unsaved edits");
// A question by its text, and by its title where the system shows one (macOS shows none on a message box).
bool isBox(const QMessageBox& box, const QString& title, const char* text) {
#ifndef Q_OS_MACOS
    if (box.windowTitle() != title) return false;
#else
    Q_UNUSED(title);
#endif
    return box.text().startsWith(QLatin1String(text));
}

Composition seed() {
    Composition c;
    c.title = "Kept";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
std::string json(const Composition& c) { return toJson(c).dump(); }

MainWindow::Options opts(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 100;
    o.audioDevice = false;
    o.workspaceDir = song;
    o.workspaceRecoveryPrompt = true;  // as MainWindow::launch() sets it outside the smoke test
    return o;
}

// Reads the song file as another program would.
struct Stored {
    std::vector<std::string> versions;  // of main, newest first
    std::string music;                  // of main's newest version
    QStringList branches;
    bool closedNormally = false;
};
Stored stored(const QString& song) {
    Stored s;
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((song + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return s;
    auto service = ws::WorkspaceService::open(*store.value());
    if (!service.ok()) return s;
    if (auto h = service->history("main", ws::kMaxHistoryLimit); h.ok())
        for (const auto& v : h.value()) s.versions.push_back(v.record.id.str());
    auto head = service->snapshot("main");
    if (head.ok()) s.music = json(head->envelope.score);
    if (auto all = service->branches(); all.ok())
        for (const auto& b : all.value()) s.branches << QString::fromStdString(b.name);
    if (auto c = service->latestCheckpoint("main"); c.ok() && c.value() && head.ok())
        s.closedNormally = c.value()->record.reason == ws::CheckpointReason::Close && c.value()->record.revision == head->revision.id;
    return s;
}

QStringList keptFiles(const QString& folder) { return QDir(folder + "/kept-edits").entryList({QStringLiteral("*.json")}, QDir::Files); }
QString keptText(const QString& folder) {
    const QStringList files = keptFiles(folder);
    QFile f(folder + "/kept-edits/" + files.value(0));
    return !files.isEmpty() && f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

// Answers every message box: "Recover song" with Recover, the offer and its second question with the next of `answers`
// (none left: Keep for later / Keep). Any other box is Escaped and named in `others`.
struct Person {
    QStringList answers;
    QStringList offers;       // the texts of the offers, in order
    QStringList recovers;     // the texts of "Recover song"
    int discardQuestions = 0;
    QStringList others;
    std::function<void()> beforeAnswer;  // while the offer is shown
    QMessageBox* last = nullptr;  // one answer per box: on macOS Escape takes effect 100 ms later, and a new press starts that again
    QTimer timer;
    explicit Person(QStringList a = {}) : answers(std::move(a)) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this] { look(); });
        timer.start();
    }
    void look() {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box || !box->isVisible() || box == last) return;
        last = box;
        QObject::connect(box, &QDialog::finished, &timer, [this] { last = nullptr; });  // the next one may get the same address
        const QString text = box->text() + QLatin1Char('\n') + box->informativeText();
        QString click;
        if (isBox(*box, kRecover, "The last session of this song did not close normally.")) {
            recovers << text;
            click = QStringLiteral("Recover");
        } else if (isBox(*box, kOffer, "An earlier session of this song ended with edits that could not be saved.")) {
            offers << text;
            if (beforeAnswer) beforeAnswer();
            click = answers.isEmpty() ? QStringLiteral("Keep for later") : answers.takeFirst();
        } else if (isBox(*box, kDiscard, "Discard these edits?")) {
            ++discardQuestions;
            click = answers.isEmpty() ? QStringLiteral("Keep") : answers.takeFirst();
        } else {
            others << box->windowTitle() + QStringLiteral(": ") + text;
        }
        for (QAbstractButton* b : box->buttons())
            if (b->text().remove(QLatin1Char('&')) == click) return b->click();
        QTest::keyClick(box, Qt::Key_Escape);  // also the answer "Escape"
    }
};

// Windows' end-of-session signal, as Qt gives it to the window. The window doesn't look at the session manager, which
// only Qt can make.
void windowsEndsTheSession() {
    alignas(16) static char notUsed[256] = {};
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
}

struct Studio {
    std::unique_ptr<MainWindow> w;
    explicit Studio(const MainWindow::Options& o) : w(std::make_unique<MainWindow>(o)) {}
    StudioDocument& doc() { return *w->document(); }
    bool start() {  // the first version
        QString why;
        return doc().attached() && doc().setComposition(seed(), QStringLiteral("song")) && doc().flushAutosave(&why);
    }
    bool raise(const QString& name, int note) {
        return doc().apply(name, [note](Composition& c) {
            c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += 12;
            return okStatus();
        });
    }
    bool anotherWriter() {
        auto other = ws::DocumentBridge::attach(*doc().workspaceService());
        if (!other.ok()) return false;
        Composition c = other->score();
        c.title = "Another writer";
        return other->edit(c, "another writer").ok();
    }
    ws::SqliteWorkspaceStore* store() { return dynamic_cast<ws::SqliteWorkspaceStore*>(&doc().workspaceService()->store()); }
    void fullDisk() {
        doc().setOffThreadStoreAllowed(false);  // the saves use this store
        store()->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
            if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "the disk is full"};
            return std::nullopt;
        });
    }
    void diskHasRoom() { store()->setStatementHookForTest({}); }
};

// A session that crashed with one edit that could not be stored. Gives the music that its window showed.
std::string crashedWithUnsavedEdit(QTemporaryDir& d, const QString& song) {
    Studio s(opts(d, song));
    if (!s.start()) return {};
    s.fullDisk();
    if (!s.raise(QStringLiteral("Move note"), 1)) return {};
    if (!QTest::qWaitFor([&] { return keptText(song).contains(QStringLiteral("Move note")); }, 5000)) return {};
    return json(s.doc().comp());
}

QString unsavedBranch(const QStringList& branches) { return branches.filter(QStringLiteral("Unsaved edits ")).value(0); }
QString all(const QStringList& l) { return l.join(QStringLiteral(" | ")); }
}  // namespace

class TestMg4370UnsavedEditSurvives : public QObject {
    Q_OBJECT
private slots:
    void refusedEditKept();
    void waitingEditKept();
    void failedSaveKept();
    void crashKept();
    void offerEveryDoor();
    void newerVersionUntouched();
    void choices();
    void normalClose();
};

// AC-1: another writer's version came under the edit, an action's save was refused, and then Windows ends the session.
void TestMg4370UnsavedEditSurvives::refusedEditKept() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    std::string shown;
    Stored before;
    {
        Studio s(opts(d, song));
        QVERIFY(s.start());
        QVERIFY(s.raise(QStringLiteral("Move note"), 1) && s.anotherWriter());
        QVERIFY(!s.doc().flushAutosave());  // refused; the edit is still in the window (MG-4132)
        QVERIFY(s.doc().hasPendingEdits());
        shown = json(s.doc().comp());
        before = stored(song);
        Person nobody;
        windowsEndsTheSession();
        QCoreApplication::processEvents();
        QVERIFY2(nobody.others.isEmpty() && nobody.offers.isEmpty(), qPrintable(all(nobody.others)));
    }
    const Stored after = stored(song);
    QCOMPARE(after.versions, before.versions);  // the other writer's song is as it was
    Person p({QStringLiteral("Put them back")});
    Studio next(opts(d, song));
    QVERIFY2(p.offers.size() == 1, "the edit is lost: the next start offered nothing");
    QVERIFY2(p.offers[0].contains(QStringLiteral("Move note")) && p.offers[0].contains(QStringLiteral("changed elsewhere")), qPrintable(p.offers[0]));
    QVERIFY2(after.closedNormally && p.recovers.isEmpty(), "the song is whole: it is not asked about a second time");
    const QString branch = unsavedBranch(next.doc().branchNames());
    QVERIFY2(!branch.isEmpty(), qPrintable(all(next.doc().branchNames())));
    QVERIFY(next.doc().switchBranch(branch));
    QCOMPARE(json(next.doc().comp()), shown);
}

// AC-1: the edit still waits for its first save when Windows ends the session, and that save is refused. Afterwards the
// program closes its window: nobody is asked.
void TestMg4370UnsavedEditSurvives::waitingEditKept() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    std::string shown;
    {
        auto o = opts(d, song);
        o.autosaveDebounceMs = 2000;
        Studio s(o);
        s.w->show();
        QVERIFY(s.start());
        QVERIFY(s.raise(QStringLiteral("Move note"), 2) && s.anotherWriter());
        shown = json(s.doc().comp());
        Person nobody;
        windowsEndsTheSession();
        windowsEndsTheSession();  // twice is no second file
        QCOMPARE(keptFiles(song).size(), 1);
        QVERIFY2(json(s.doc().comp()) == shown, "the edit was taken back while nobody could read it");
        QVERIFY(s.w->close());
        QVERIFY2(nobody.others.isEmpty(), qPrintable(all(nobody.others)));
        QCOMPARE(keptFiles(song).size(), 1);
    }
    Person p({QStringLiteral("Put them back")});
    Studio next(opts(d, song));
    QVERIFY2(p.offers.size() == 1 && p.offers[0].contains(QStringLiteral("Move note")), "the edit is lost: the next start offered nothing");
    QVERIFY(next.doc().switchBranch(unsavedBranch(next.doc().branchNames())));
    QCOMPARE(json(next.doc().comp()), shown);
}

// AC-1: the disk is full. The close is not recorded as normal, the reason is named, and the edits come back on the same
// branch. Second round: the song's folder takes no file, so the studio's own folder has it.
void TestMg4370UnsavedEditSurvives::failedSaveKept() {
    for (const bool folderTakesFiles : {true, false}) {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        std::string shown;
        Stored before;
        {
            Studio s(opts(d, song));
            QVERIFY(s.start());
            if (!folderTakesFiles) {
                QFile inTheWay(song + "/kept-edits");  // a file where the folder should be
                QVERIFY(inTheWay.open(QIODevice::WriteOnly));
            }
            before = stored(song);
            s.fullDisk();
            QVERIFY(s.raise(QStringLiteral("Move note"), 3));
            shown = json(s.doc().comp());
            Person nobody;
            windowsEndsTheSession();
            QCOMPARE(keptFiles(folderTakesFiles ? song : d.path()).size(), 1);
            QVERIFY(s.w->close());
            QVERIFY2(nobody.others.isEmpty(), qPrintable(all(nobody.others)));
        }
        const Stored after = stored(song);
        QCOMPARE(after.versions, before.versions);
        QVERIFY2(!after.closedNormally, "a close with a failed save was recorded as normal");
        Person p({QStringLiteral("Put them back")});
        Studio next(opts(d, song));
        QVERIFY2(p.recovers.size() == 1 && p.recovers[0].contains(QStringLiteral("edits were not saved and are kept: Move note")),
                 qPrintable(all(p.recovers)));
        QVERIFY2(p.offers.size() == 1 && p.offers[0].contains(QStringLiteral("disk is full")), qPrintable(all(p.offers)));
        QCOMPARE(json(next.doc().comp()), shown);
        QCOMPARE(next.doc().activeBranch(), QStringLiteral("main"));
        QCOMPARE(stored(song).versions.size(), before.versions.size() + 1);
        QVERIFY(keptFiles(song).isEmpty() && keptFiles(d.path()).isEmpty());
        next.doc().undo();
        QCOMPARE(json(next.doc().comp()), before.music);  // Undo takes them out again
    }
}

// AC-1: no close at all. Three edits, the last two made while the first was unsaved already.
void TestMg4370UnsavedEditSurvives::crashKept() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    std::string shown;
    {
        Studio s(opts(d, song));
        QVERIFY(s.start());
        s.fullDisk();
        QVERIFY(s.raise(QStringLiteral("First edit"), 0));
        QTRY_VERIFY2_WITH_TIMEOUT(keptText(song).contains(QStringLiteral("First edit")), "the unsaved edit is in no file before a crash", 5000);
        QVERIFY(s.raise(QStringLiteral("Second edit"), 1) && s.raise(QStringLiteral("Third edit"), 2));
        QTRY_VERIFY2_WITH_TIMEOUT(keptText(song).contains(QStringLiteral("Third edit")), "a later edit is not in the file after one second", 1000);
        QCOMPARE(keptFiles(song).size(), 1);
        shown = json(s.doc().comp());
    }
    Person p({QStringLiteral("Put them back")});
    Studio next(opts(d, song));
    QCOMPARE(p.offers.size(), 1);
    QVERIFY2(p.offers[0].contains(QStringLiteral("First edit; Second edit; Third edit")), qPrintable(p.offers[0]));
    QCOMPARE(json(next.doc().comp()), shown);
    QVERIFY2(next.w->statusBar()->currentMessage().contains(QStringLiteral("The edits are back: First edit")),
             qPrintable(next.w->statusBar()->currentMessage()));
}

// AC-2: a start with the song, the start screen's recent song, and a window that asks no questions.
void TestMg4370UnsavedEditSurvives::offerEveryDoor() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    QVERIFY(!crashedWithUnsavedEdit(d, song).empty());
    {
        Person p({QStringLiteral("Keep for later")});
        Studio start(opts(d, song));
        QVERIFY2(p.offers.size() == 1, "door program start: no offer");
        QVERIFY(start.w->close());
    }
    {
        Person p({QStringLiteral("Escape")});
        Studio menu(opts(d, QString()));
        const Status st = menu.w->openSongWorkspace(song, QStringLiteral("song"));  // what the start screen's recent song calls
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        QVERIFY2(p.offers.size() == 1, "door start screen: no offer");
        QVERIFY(menu.w->close());
    }
    {
        auto o = opts(d, song);
        o.workspaceRecoveryPrompt = false;
        Person p;
        Studio silent(o);
        QVERIFY(p.offers.isEmpty() && p.others.isEmpty());
        QVERIFY2(silent.w->statusBar()->currentMessage().contains(QStringLiteral("1 kept edit(s)")), qPrintable(silent.w->statusBar()->currentMessage()));
        QVERIFY(silent.w->close());
    }
    QCOMPARE(keptFiles(song).size(), 1);
}

// AC-2: the song got a newer version since. It stays; the edits go to a branch of their own.
void TestMg4370UnsavedEditSurvives::newerVersionUntouched() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    const std::string shown = crashedWithUnsavedEdit(d, song);
    QVERIFY(!shown.empty());
    {
        StudioDocument later;
        QVERIFY(later.attachWorkspace(song).ok());
        QVERIFY(later.apply(QStringLiteral("later work"), [](Composition& c) {
            c.tracks[0].notes[3].pitch = 40;
            return okStatus();
        }));
        QVERIFY(later.shutdown().ok());
    }
    const Stored before = stored(song);
    Person p({QStringLiteral("Put them back")});
    Studio next(opts(d, song));
    QCOMPARE(p.offers.size(), 1);
    QVERIFY2(p.offers[0].contains(QStringLiteral("on a new branch")), qPrintable(p.offers[0]));
    const Stored after = stored(song);
    QVERIFY2(after.versions == before.versions && after.music == before.music, "the newer version was written over");
    QCOMPARE(json(next.doc().comp()), before.music);
    QCOMPARE(after.branches.size(), before.branches.size() + 1);
    const QString branch = unsavedBranch(after.branches);
    QVERIFY(!branch.isEmpty());
    QVERIFY2(next.w->statusBar()->currentMessage().contains(branch), qPrintable(next.w->statusBar()->currentMessage()));
    QVERIFY(keptFiles(song).isEmpty());
    QVERIFY(next.doc().switchBranch(branch));
    QCOMPARE(json(next.doc().comp()), shown);
}

// AC-2: no choice loses the edits unless the person confirms it.
void TestMg4370UnsavedEditSurvives::choices() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    const std::string shown = crashedWithUnsavedEdit(d, song);
    QVERIFY(!shown.empty());
    const Stored before = stored(song);
    const QString files = d.filePath("files");
    QVERIFY(QDir().mkpath(files));
    const auto open = [&](Studio& s) {
        s.w->setRecoveryFolderChooser([files] { return files; });
        return s.w->openSongWorkspace(song, QStringLiteral("song")).ok();
    };
    {  // as a file: the same offer comes again
        Person p({QStringLiteral("Save as a file...")});
        Studio s(opts(d, QString()));
        QVERIFY(open(s));
        QCOMPARE(p.offers.size(), 2);
        const QStringList written = QDir(files).entryList({QStringLiteral("*.mgproj")}, QDir::Files);
        QCOMPARE(written.size(), 1);
        const auto copy = loadProject((files + "/" + written[0]).toStdString());
        QVERIFY(copy.ok());
        QCOMPARE(json(copy.value()), shown);
    }
    {  // Discard, but not confirmed
        Person p({QStringLiteral("Discard..."), QStringLiteral("Keep")});
        Studio s(opts(d, QString()));
        QVERIFY(open(s));
        QVERIFY2(p.discardQuestions == 1, "the edits were deleted without a second question");
        QCOMPARE(p.offers.size(), 2);
        QCOMPARE(keptFiles(song).size(), 1);
    }
    {  // the song can't be written when they are put back: told, and kept
        Person p({QStringLiteral("Put them back")});
        Studio s(opts(d, QString()));
        p.beforeAnswer = [&] { s.fullDisk(); };
        QVERIFY(open(s));
        const QString said = s.w->statusBar()->currentMessage();
        QVERIFY2(said.contains(QStringLiteral("were not put back")) && said.contains(QStringLiteral("disk is full")), qPrintable(said));
        QCOMPARE(keptFiles(song).size(), 1);
        s.diskHasRoom();
    }
    {  // another window has the song: read-only, no offer, nothing changed
        StudioDocument first;
        QVERIFY(first.attachWorkspace(song).ok());
        Person p;
        Studio s(opts(d, QString()));
        QVERIFY(open(s));
        QVERIFY(s.doc().workspaceReadOnly());
        QVERIFY(p.offers.isEmpty());
        QCOMPARE(keptFiles(song).size(), 1);
    }
    QCOMPARE(stored(song).versions, before.versions);
    {  // Discard and confirmed
        Person p({QStringLiteral("Discard..."), QStringLiteral("Discard")});
        Studio s(opts(d, QString()));
        QVERIFY(open(s));
        QCOMPARE(p.discardQuestions, 1);
        QVERIFY(keptFiles(song).isEmpty());
        QVERIFY(s.w->close());
    }
    Person p;
    Studio s(opts(d, QString()));
    QVERIFY(open(s));
    QVERIFY2(p.offers.isEmpty(), "discarded edits were offered again");
    QCOMPARE(stored(song).versions, before.versions);
}

// AC-3: a close without unsaved edits, and the ways in which unsaved edits end by themselves or by the person's word.
void TestMg4370UnsavedEditSurvives::normalClose() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    const auto fileComes = [&] { return QTest::qWaitFor([&] { return keptFiles(song).size() == 1; }, 5000); };
    {
        Person nobody;
        Studio s(opts(d, song));
        s.w->show();
        QVERIFY(s.start());
        QVERIFY(s.raise(QStringLiteral("Saved edit"), 0));
        windowsEndsTheSession();
        QVERIFY(s.w->close());
        QVERIFY(nobody.others.isEmpty() && nobody.offers.isEmpty());
    }
    QVERIFY(stored(song).closedNormally);
    QVERIFY2(!QFileInfo::exists(song + "/kept-edits"), "a normal close left a kept edit");
    {
        Person p;
        Studio s(opts(d, song));
        QVERIFY(p.recovers.isEmpty() && p.offers.isEmpty() && p.others.isEmpty());
        // Saved after all.
        s.fullDisk();
        QVERIFY(s.raise(QStringLiteral("Late edit"), 1) && fileComes());
        s.diskHasRoom();
        QVERIFY(s.doc().flushAutosave());
        QVERIFY2(keptFiles(song).isEmpty(), "the edit is saved, but its file is still there");
        // Taken out with Undo.
        QVERIFY(s.raise(QStringLiteral("Refused edit"), 2) && s.anotherWriter() && !s.doc().flushAutosave());
        QVERIFY(fileComes());
        s.doc().undo();
        QVERIFY(!s.doc().hasPendingEdits());
        QVERIFY2(keptFiles(song).isEmpty(), "the edit was taken out, but its file is still there");
        // Given up at the close question.
        s.fullDisk();
        QVERIFY(s.raise(QStringLiteral("Unwanted edit"), 3) && fileComes());
        s.w->setCloseDecider([] { return 1; });  // Close anyway (discard)
        QVERIFY(s.w->close());
        QVERIFY2(keptFiles(song).isEmpty(), "the person discarded the edit, but its file is still there");
    }
    Person p;
    Studio s(opts(d, song));
    QVERIFY2(p.offers.isEmpty(), "discarded edits were offered again");
}

MG_QTEST_MAIN(test_mg4370_unsaved_edit_survives, TestMg4370UnsavedEditSurvives)
#include "test_mg4370_unsaved_edit_survives.moc"
