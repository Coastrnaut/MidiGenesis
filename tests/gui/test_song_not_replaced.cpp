// MG-3935: Import MIDI, Open song text, Open from library, Compose and New say so when the song was not replaced (offscreen,
// main window, real folder, the studio's real delay of 500 ms). A refused or failed command changes nothing and reports no
// success; a composed song that was refused is kept and can be put in place without composing it again.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QFile>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::FlowState;

namespace {

const QStringList kCommands{"Import MIDI", "Open song text", "Open from library", "Compose", "New"};

std::string dump(const Composition& c) { return toJson(c).dump(); }

Composition song(const char* title, int pitch) {
    Composition c;
    c.title = title;
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = name == std::string("Bass") ? TrackRole::Bass : TrackRole::Lead;
        t.channel = static_cast<int>(c.tracks.size());
        for (int i = 0; i < 16; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, pitch + i % 5, 80});
        c.tracks.push_back(t);
        pitch -= 24;
    }
    return c;
}

void lockBass(Composition& c, bool on) { c.tracks[1].locked = on; }

MainWindow::Options options(QTemporaryDir& d, const char* shell, bool folder = true) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    if (folder) o.workspaceDir = d.filePath("song.mgworkspace");
    return o;
}

// Another program's own connection to the same folder.
struct OtherProgram {
    std::unique_ptr<ws::WorkspaceStore> store;
    std::optional<ws::WorkspaceService> service;
    explicit OtherProgram(const QString& dir) {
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
        return b->edit(c, "other program").ok();
    }
    std::size_t versions() {
        auto h = service->history("main", ws::kMaxHistoryLimit);
        return h.ok() ? h->size() : 0;
    }
    Composition head() { return service->snapshot("main")->envelope.score; }
};

bool write(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
}

// Runs one of the five commands as a person does; its answer is what a program would get.
Status run(MainWindow& w, const QTemporaryDir& d, const QString& command) {
    if (command == "Import MIDI") {
        const auto bytes = midi::writeSmf(midi::compositionToSmf(song("tune", 70)));
        const QString path = d.filePath("tune.mid");
        if (!write(path, QByteArray(reinterpret_cast<const char*>(bytes.data()), static_cast<qsizetype>(bytes.size()))))
            return Status::fail("test.file", "tune.mid");
        return w.importMidiFile(path);
    }
    if (command == "Open song text") {
        const QString path = d.filePath("tune.txt");
        if (!write(path, "SONG \"From text\"\nTEMPO 120\nPAT beat KIT\nkick X...X...X...X...\nSECTION \"A\" bars=2\n1-2 beat\nEND OF SONG\n")) return Status::fail("test.file", "tune.txt");
        return w.importSongText(path);
    }
    if (command == "Open from library") {
        const QString path = d.filePath("composition.json");
        if (!write(path, QByteArray::fromStdString(dump(song("From library", 74))))) return Status::fail("test.file", "composition.json");
        return w.openLibraryEntry(path);
    }
    if (command == "Compose") {
        bool ended = false;
        int job = -1;
        QObject guard;
        QObject::connect(w.jobs(), &JobManager::jobFinished, &guard, [&](int id, const QString&) { ended = ended || id == job; });
        job = w.startComposeJob("Compose", [](JobContext) -> Result<Composition> { return song("Composed", 72); });
        for (int i = 0; i < 1000 && !ended; ++i) QTest::qWait(10);
        QCoreApplication::processEvents();  // the window's own answer to the end of the job
        if (!ended) return Status::fail("test.job", "the job did not end");
        return w.keptSongJob() == job ? Status::fail("test.kept", w.keptSongReason().toStdString()) : okStatus();
    }
    // New asks in a song folder; the person chooses to empty this song.
    if (w.document()->attached())
        QTimer::singleShot(50, &w, [] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            if (auto* empty = box->findChild<QAbstractButton*>("newEmptyThisSongButton")) empty->click();
            else box->reject();
        });
    return w.newSongCommand();
}

bool isSuccessText(const QString& text) {
    return text.startsWith("Imported") || text.startsWith("Opened") || text.startsWith("Compose done");
}

mg::shell::NotificationCenter& notices(MainWindow& w) { return w.studioShell()->notifications()->center(); }

const mg::shell::Notice* noticeOfJob(MainWindow& w, int job) { return notices(w).find("job:" + std::to_string(job)); }

}  // namespace

class TestSongNotReplaced : public QObject {
    Q_OBJECT
private slots:
    void fiveCommandsOnALockedSong();
    void fiveCommandsWithoutLocks();
    void fiveCommandsOnAClassicSong();
    void waitingEditsAndOtherWriters();
    void readOnlyFolder();
    void failedStoreIsNotImported();
    void composedSongIsKept();
    void pageOffersTheKeptSong();
    void classicWindowKeepsTheSong();
};

void TestSongNotReplaced::fiveCommandsOnALockedSong() {
    for (const QString& command : kCommands) {
        QTemporaryDir dir;
        const auto o = options(dir, "studio2");
        MainWindow w(o);
        w.show();
        auto* doc = w.document();
        QVERIFY(doc->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
        QVERIFY(doc->apply("lock", [](Composition& c) { lockBass(c, true); return okStatus(); }));
        QVERIFY(doc->flushAutosave());
        OtherProgram reader(o.workspaceDir);
        const std::size_t versions = reader.versions();
        const std::string before = dump(doc->comp());
        const auto report = doc->importReport();
        const QString path = doc->path();
        const bool undo = doc->canUndo(), redo = doc->canRedo();
        QStringList texts;
        connect(w.statusBar(), &QStatusBar::messageChanged, &w, [&](const QString& t) { texts << t; });
        QSignalSpy loaded(doc, &StudioDocument::songLoaded);

        const Status st = run(w, dir, command);
        QVERIFY2(!st.ok(), qPrintable(command));
        const QString said = w.statusText();
        QVERIFY2(said.startsWith(command + ": the song was not replaced: track 'Bass' is locked"), qPrintable(said));
        QVERIFY2(said.contains("The song is as it was. Unlock it, or start a new song folder."), qPrintable(said));
        QTest::qWait(700);  // longer than the delay: nothing comes later either
        QCOMPARE(dump(doc->comp()), before);
        QCOMPARE(reader.versions(), versions);
        QCOMPARE(loaded.count(), 0);
        QVERIFY(!doc->hasPendingEdits());
        QCOMPARE(doc->importReport(), report);
        QCOMPARE(doc->path(), path);
        QCOMPARE(doc->canUndo(), undo);
        QCOMPARE(doc->canRedo(), redo);
        for (const QString& t : texts) QVERIFY2(!isSuccessText(t), qPrintable(t));
        for (const auto& n : notices(w).notices()) QVERIFY2(!isSuccessText(QString::fromStdString(n.title)), n.title.c_str());
    }
}

void TestSongNotReplaced::fiveCommandsWithoutLocks() {
    for (const QString& command : kCommands) {
        QTemporaryDir dir;
        const auto o = options(dir, "studio2");
        MainWindow w(o);
        w.show();
        auto* doc = w.document();
        QVERIFY(doc->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
        QVERIFY(doc->flushAutosave());
        OtherProgram reader(o.workspaceDir);
        const std::size_t versions = reader.versions();
        const std::string before = dump(doc->comp());
        QSignalSpy loaded(doc, &StudioDocument::songLoaded);
        const Status st = run(w, dir, command);
        QVERIFY2(st.ok(), qPrintable(command + ": " + (st.ok() ? QString() : QString::fromStdString(st.error().message))));
        QCOMPARE(reader.versions(), versions + 1);  // stored when the command says so, not after the delay
        QCOMPARE(dump(reader.head()), dump(doc->comp()));
        QCOMPARE(loaded.count(), 1);
        if (command == "New") QVERIFY(doc->comp().tracks.empty());
        else QVERIFY2(isSuccessText(w.statusText()), qPrintable(w.statusText()));
        doc->undo();
        QCOMPARE(dump(doc->comp()), before);
    }
}

void TestSongNotReplaced::fiveCommandsOnAClassicSong() {
    for (const QString& command : kCommands) {
        QTemporaryDir dir;
        MainWindow w(options(dir, "studio2", false));
        w.show();
        auto* doc = w.document();
        Composition locked = song("Mine", 60);
        lockBass(locked, true);
        QVERIFY(doc->loadSong(locked, "seed").ok());
        QVERIFY(doc->save(dir.filePath("mine.mgproj")).ok());  // so no command asks about unsaved changes
        const std::string before = dump(doc->comp());
        QSignalSpy loaded(doc, &StudioDocument::songLoaded);
        const Status st = run(w, dir, command);
        QVERIFY2(st.ok(), qPrintable(command));
        QCOMPARE(loaded.count(), 1);
        QVERIFY(dump(doc->comp()) != before);
        if (command == "New") QVERIFY(doc->comp().tracks.empty());
        else QVERIFY2(isSuccessText(w.statusText()), qPrintable(w.statusText()));
    }
}

void TestSongNotReplaced::waitingEditsAndOtherWriters() {
    QTemporaryDir dir;
    const auto o = options(dir, "studio2");
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    OtherProgram other(o.workspaceDir);
    std::size_t versions = other.versions();

    // A waiting edit becomes a version of the old song first.
    const auto raise = [](Composition& c) { c.tracks[0].notes[0].pitch += 1; return okStatus(); };
    QVERIFY(doc->apply("Move note", raise));
    QVERIFY(doc->hasPendingEdits());
    const std::string edited = dump(doc->comp());
    QVERIFY(run(w, dir, "Open from library").ok());
    QCOMPARE(other.versions(), versions + 2);
    doc->undo();
    QCOMPARE(dump(doc->comp()), edited);
    doc->redo();

    // The same song again: success, and no version.
    versions = other.versions();
    QVERIFY(run(w, dir, "Open from library").ok());
    QVERIFY(isSuccessText(w.statusText()));
    QCOMPARE(other.versions(), versions);

    // Another program was faster: its song is shown, and the command works when it is repeated.
    QVERIFY(other.changeTitle("Theirs"));
    const std::string theirs = dump(other.head());
    versions = other.versions();
    QVERIFY(!run(w, dir, "Import MIDI").ok());
    QCOMPARE(w.statusText(), QString("Import MIDI: the song was not replaced: the song was changed elsewhere. Please try again."));
    QCOMPARE(dump(doc->comp()), theirs);
    QCOMPARE(other.versions(), versions);
    QVERIFY(run(w, dir, "Import MIDI").ok());
    QCOMPARE(other.versions(), versions + 1);
}

void TestSongNotReplaced::readOnlyFolder() {
    QTemporaryDir dir;
    const auto o = options(dir, "studio2");
    MainWindow first(o);
    first.show();
    QVERIFY(first.document()->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
    QVERIFY(first.document()->flushAutosave());
    auto o2 = o;
    o2.settingsFile = dir.filePath("settings2.ini");
    o2.journalPath = dir.filePath("recovery2.mgj");
    o2.libraryPath = dir.filePath("library2.sqlite");
    MainWindow second(o2);  // the first window holds the folder
    second.show();
    QVERIFY(second.document()->workspaceReadOnly());
    const std::string before = dump(second.document()->comp());
    QVERIFY(!run(second, dir, "Import MIDI").ok());
    QCOMPARE(second.statusText(), QString("Import MIDI: the song was not replaced: the song folder is open for reading only."));
    QCOMPARE(dump(second.document()->comp()), before);
}

void TestSongNotReplaced::failedStoreIsNotImported() {
    QTemporaryDir dir;
    const auto o = options(dir, "studio2");
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
    QVERIFY(doc->flushAutosave());
    const std::string before = dump(doc->comp());
    OtherProgram reader(o.workspaceDir);
    const std::size_t versions = reader.versions();
    QStringList texts;
    connect(w.statusBar(), &QStatusBar::messageChanged, &w, [&](const QString& t) { texts << t; });
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "database or disk is full"};
        return std::nullopt;
    });
    QVERIFY(!run(w, dir, "Import MIDI").ok());
    QCOMPARE(w.statusText(), QString("Import MIDI: the new song was not stored: database or disk is full. The song is as it was."));
    QTest::qWait(700);
    QCOMPARE(dump(doc->comp()), before);
    QVERIFY(!doc->hasPendingEdits());
    for (const QString& t : texts) QVERIFY2(!isSuccessText(t), qPrintable(t));
    sql->setStatementHookForTest({});
    QCOMPARE(reader.versions(), versions);
    QVERIFY(run(w, dir, "Import MIDI").ok());
    QVERIFY(isSuccessText(w.statusText()));
    QCOMPARE(reader.versions(), versions + 1);
}

void TestSongNotReplaced::composedSongIsKept() {
    QTemporaryDir dir;
    const auto o = options(dir, "studio2");
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QCOMPARE(QString::fromStdString(w.useComposedSong().error().code), QString("compose.none_kept"));
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
    QVERIFY(doc->apply("lock", [](Composition& c) { lockBass(c, true); return okStatus(); }));
    QVERIFY(!run(w, dir, "Compose").ok());
    QVERIFY(w.keptSongJob().has_value());
    const int job = *w.keptSongJob();
    QVERIFY2(w.statusText().contains("The composed song is kept until you compose again or close the studio"), qPrintable(w.statusText()));

    const auto* n = noticeOfJob(w, job);
    QVERIFY(n);
    QCOMPARE(QString::fromStdString(n->title), QString("Compose: the composed song is not in place"));
    QCOMPARE(n->count, std::uint64_t(1));
    QVERIFY(!n->resolved);
    QCOMPARE(n->actions.size(), std::size_t(1));

    // Still locked: refused in the same words, and still kept.
    const QString said = w.statusText();
    auto* banner = w.findChild<NotificationBanner*>("notificationBanner");
    QVERIFY(banner && banner->isVisible());
    QCOMPARE(banner->actionButtons().size(), 1);
    QCOMPARE(banner->actionButtons().front()->accessibleName(), QString("Use the composed song"));
    QVERIFY(QTest::qWaitForWindowActive(&w));
    banner->actionButtons().front()->setFocus(Qt::TabFocusReason);  // without the focus on a button Space plays the song
    QVERIFY(banner->actionButtons().front()->hasFocus());
    QTest::keyClick(banner->actionButtons().front(), Qt::Key_Space);
    QCOMPARE(w.statusText(), said);
    QCOMPARE(w.keptSongJob(), std::optional<int>(job));

    // A second composition that is cancelled or fails does not take its place.
    const int failed = w.startComposeJob("Compose", [](JobContext) -> Result<Composition> { return Error{"plan.key", "planned failure"}; });
    QTRY_COMPARE_WITH_TIMEOUT(w.jobs()->state(failed), QString("failed"), 10000);
    QTRY_VERIFY(!w.lastGenerationFailure().isEmpty());
    QCOMPARE(w.keptSongJob(), std::optional<int>(job));

    // Dismissing the notice does not drop the song. After unlocking, exactly that song is in place.
    (void)notices(w).dismiss(noticeOfJob(w, job)->id);
    QCOMPARE(w.keptSongJob(), std::optional<int>(job));
    QVERIFY(doc->apply("unlock", [](Composition& c) { lockBass(c, false); return okStatus(); }));
    const auto jobs = w.jobs()->states().size();
    QVERIFY(w.useComposedSong().ok());
    QCOMPARE(dump(doc->comp()), dump(song("Composed", 72)));
    QCOMPARE(dump(OtherProgram(o.workspaceDir).head()), dump(song("Composed", 72)));
    QCOMPARE(w.jobs()->states().size(), jobs);  // nothing was composed again
    QVERIFY(w.statusText().startsWith("Compose done"));
    QVERIFY(!w.keptSongJob().has_value());
    if (const auto* after = noticeOfJob(w, job)) QVERIFY(after->resolved);

    // A later composition takes the place of a kept one.
    QVERIFY(doc->apply("lock", [](Composition& c) { lockBass(c, true); return okStatus(); }));
    const int second = w.startComposeJob("Compose", [](JobContext) -> Result<Composition> { return song("Second", 65); });
    QTRY_COMPARE_WITH_TIMEOUT(w.keptSongJob(), std::optional<int>(second), 10000);
    const int third = w.startComposeJob("Compose", [](JobContext) -> Result<Composition> { return song("Third", 66); });
    QTRY_COMPARE_WITH_TIMEOUT(w.keptSongJob(), std::optional<int>(third), 10000);
    if (const auto* old = noticeOfJob(w, second)) QVERIFY(old->resolved);
    QVERIFY(doc->apply("unlock", [](Composition& c) { lockBass(c, false); return okStatus(); }));
    QVERIFY(w.useComposedSong().ok());
    QCOMPARE(doc->comp().title, std::string("Third"));

    // MG-4051 on a kept song: that the AI plan failed is told at once and in one notice, also after the song is used.
    const auto told = [&w] {
        std::uint64_t n = 0;
        for (const auto& x : notices(w).notices())
            if ((x.title + " " + x.happened + " " + x.details).find("Compose: the AI plan failed") != std::string::npos) n += x.count;
        return n;
    };
    QVERIFY(doc->apply("lock", [](Composition& c) { lockBass(c, true); return okStatus(); }));
    const int offline = w.startComposeJob("Compose", [](JobContext) -> Result<Composition> {
        Composition c = song("Offline", 67);
        c.metadata["planProvenance"] = "algorithmic";
        c.metadata["planNote"] = "provider mock failed: mock.timeout";
        return c;
    });
    QTRY_COMPARE_WITH_TIMEOUT(w.keptSongJob(), std::optional<int>(offline), 10000);
    QVERIFY2(w.statusText().contains("made offline: the AI plan failed"), qPrintable(w.statusText()));
    QCOMPARE(told(), std::uint64_t(1));
    QVERIFY(doc->apply("unlock", [](Composition& c) { lockBass(c, false); return okStatus(); }));
    QVERIFY(w.useComposedSong().ok());
    QVERIFY2(w.statusText().contains("made offline: the AI plan failed"), qPrintable(w.statusText()));
    QCOMPARE(told(), std::uint64_t(1));
}

void TestSongNotReplaced::pageOffersTheKeptSong() {
    QTemporaryDir dir;
    const auto o = options(dir, "studio2");
    MainWindow w(o);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    auto* doc = w.document();
    auto* page = w.studioShell()->composePage();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
    QVERIFY(doc->apply("lock", [](Composition& c) { lockBass(c, true); return okStatus(); }));
    const std::string before = dump(doc->comp());
    page->promptEdit()->setPlainText("calm piano in c");
    page->lengthBox()->setValue(30);
    QVERIFY(page->create());
    QTRY_COMPARE_WITH_TIMEOUT(page->flow().state(), FlowState::Kept, 60000);
    QCOMPARE(dump(doc->comp()), before);
    QVERIFY2(page->stateLabel()->text().contains("the song was not replaced: track 'Bass' is locked"), qPrintable(page->stateLabel()->text()));
    QVERIFY(page->exportButton()->isHidden());
    QCOMPARE(page->nextButton()->text(), QString("Use the composed song"));
    QCOMPARE(page->nextButton()->accessibleName(), QString("Use the composed song"));
    page->promptEdit()->setPlainText("calm piano in d");  // the brief changes, the song is still kept
    QCOMPARE(page->flow().state(), FlowState::Kept);

    QVERIFY(doc->apply("unlock", [](Composition& c) { lockBass(c, false); return okStatus(); }));
    const auto jobs = w.jobs()->states().size();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    page->nextButton()->setFocus(Qt::TabFocusReason);
    QVERIFY(page->nextButton()->hasFocus());
    QTest::keyClick(page->nextButton(), Qt::Key_Space);
    QCOMPARE(page->flow().state(), FlowState::Created);
    QVERIFY(dump(doc->comp()) != before);
    QCOMPARE(w.jobs()->states().size(), jobs);
    QVERIFY(!page->exportButton()->isHidden());
}

void TestSongNotReplaced::classicWindowKeepsTheSong() {
    QTemporaryDir dir;
    const auto o = options(dir, "classic");
    MainWindow w(o);
    w.show();
    auto* doc = w.document();
    QVERIFY(doc->apply("seed", [](Composition& c) { c = song("Mine", 60); return okStatus(); }));
    QVERIFY(doc->apply("lock", [](Composition& c) { lockBass(c, true); return okStatus(); }));
    const std::string before = dump(doc->comp());
    (void)run(w, dir, "Compose");
    QTRY_VERIFY_WITH_TIMEOUT(w.statusText().startsWith("Compose: the song was not replaced: track 'Bass' is locked"), 10000);
    // MG-4843: it has no notices, so its status line and the menu lead to the kept song.
    QVERIFY(w.statusText().endsWith("Generate > \"Use the composed song\" puts it in place."));
    QVERIFY(w.keptSongJob().has_value());
    QCOMPARE(dump(doc->comp()), before);
    QVERIFY(doc->apply("unlock", [](Composition& c) { lockBass(c, false); return okStatus(); }));
    w.findChild<QAction*>("actionUseComposedSong")->trigger();
    QCOMPARE(dump(doc->comp()), dump(song("Composed", 72)));
    QVERIFY(!w.keptSongJob().has_value());
}

MG_QTEST_MAIN(test_song_not_replaced, TestSongNotReplaced)
#include "test_song_not_replaced.moc"
