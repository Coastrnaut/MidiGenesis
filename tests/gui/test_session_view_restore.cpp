// MG-404 session view restore in the Studio 2.0 shell (--shell=studio2), over an on-disk song workspace and .mgproj
// files. Acceptance: reopen restores preferences without altering the music revision.
// - set workspace, level, roll zoom and scroll, hidden and active tracks and the inspector; close; reopen the same
//   workspace: every field is back; the stored head sequence, the history length and the header save state are
//   identical before saving, after saving and after restoring (independent read-only oracle);
// - a .mgproj file keeps its own view in the per-user settings, keyed without its path; another file and an untitled
//   song keep none;
// - a damaged stored view is ignored with a message and the current view kept;
// - a second window (read-only, the first holds the lock) restores the view but never writes it;
// - views naming tracks that no longer exist drop them.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/switcher.h"
#include "midigenesis/shell/view_session.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "project_header_bar.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::Workspace;

namespace {
struct Stored {
    std::uint64_t sequence = 0;
    std::size_t versions = 0;
    std::optional<std::string> view;
};
// Independent oracle: a separate read-only open of the workspace database.
Stored readStored(const QString& dir) {
    Stored s;
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((dir + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return s;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return s;
    auto snap = svc->snapshot("main");
    auto h = svc->history("main", ws::kMaxHistoryLimit);
    if (snap.ok()) {
        s.sequence = snap->token.sequence;
        auto v = svc->viewPreference(shell::viewScopeForBranch(snap->branch.id.str()), std::string(shell::kViewSessionKey));
        if (v.ok()) s.view = v.value();
    }
    if (h.ok()) s.versions = h->size();
    return s;
}
MainWindow::Options opts(const QString& dir, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
Composition song(int tracks = 4) {
    Composition c;
    c.title = "View fixture";
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "Track " + std::to_string(t + 1);
        tr.channel = t;
        for (int i = 0; i < 16; ++i) tr.notes.push_back({c.allocateId(), Tick(i) * 480, 240, 60 + t, 90});
        c.tracks.push_back(tr);
    }
    return c;
}
void settle() {
    for (int i = 0; i < 6; ++i) QCoreApplication::processEvents();
}
// A distinctive view: Edit at the Professional level, zoomed and scrolled, the second track hidden, the third active,
// the inspector open.
shell::ViewSession distinctView(MainWindow& w) {
    const auto& tracks = w.document()->comp().tracks;
    shell::ViewSession v;
    v.workspace = Workspace::Edit;
    v.level = Level::Professional;
    v.zoomNum = 1;
    v.zoomDen = 2;
    v.rowHeight = 14;
    v.scrollX = 960;
    v.scrollY = 700;
    v.inspectorVisible = true;
    v.hiddenTracks = {tracks[1].id};
    v.activeTrack = tracks[2].id;
    return v;
}
QString describe(const shell::ViewSession& v) {
    auto t = shell::encodeViewSession(v);
    return t.ok() ? QString::fromStdString(t.value()) : QStringLiteral("<unencodable>");
}
}  // namespace

class TestSessionViewRestore : public QObject {
    Q_OBJECT
private slots:
    void workspaceReopenRestoresWithoutNewRevision();
    void fileProjectsKeepTheirOwnView();
    void damagedViewIsIgnored();
    void readOnlyWindowNeverWrites();
    void missingTracksAreDropped();
    void anotherSongShowsAllTracks();
    void undoAcrossSongsInAWorkspace();
    void eachBranchKeepsItsView();
};

void TestSessionViewRestore::workspaceReopenRestoresWithoutNewRevision() {
    QTemporaryDir d;
    const QString ws = d.filePath("song.mgworkspace");
    shell::ViewSession want;
    Stored before;
    QString saveWordBefore;
    {
        MainWindow w(opts(d.path(), ws));
        w.resize(1600, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.document()->setComposition(song(), "seed");
        (void)w.document()->revisionToken();  // stores pending edits
        settle();
        before = readStored(ws);
        QVERIFY(before.sequence > 0);
        saveWordBefore = w.studioShell()->projectHeader()->saveLabel()->text();
        want = distinctView(w);
        w.studioShell()->applyViewSession(want);
        settle();
        const shell::ViewSession got = w.studioShell()->captureViewSession();
        QVERIFY2(got == want, qPrintable(describe(got) + " vs " + describe(want)));
        QVERIFY(w.studioShell()->saveViewSession());
        const Stored afterSave = readStored(ws);
        QCOMPARE(afterSave.sequence, before.sequence);  // no revision
        QCOMPARE(afterSave.versions, before.versions);  // no history entry
        QVERIFY(afterSave.view.has_value());
        QCOMPARE(w.studioShell()->projectHeader()->saveLabel()->text(), saveWordBefore);
        // Changing the view later is stored by itself (debounced), still without a revision.
        w.studioShell()->switchTo(Workspace::Arrange);
        QTest::qWait(1300);
        QCOMPARE(readStored(ws).sequence, before.sequence);
        QVERIFY(shell::decodeViewSession(*readStored(ws).view).value().workspace == Workspace::Arrange);
        w.studioShell()->switchTo(Workspace::Edit);
        w.close();  // the close stores the view once more
    }
    const Stored afterClose = readStored(ws);
    QCOMPARE(afterClose.sequence, before.sequence);
    QVERIFY(afterClose.view.has_value());
    // The per-user last workspace says History; the song's own view (Edit) wins.
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue(QString::fromUtf8(shell::kWorkspaceSettingKey.data()), "history");
        s.sync();
    }
    MainWindow w(opts(d.path(), ws));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    settle();
    const shell::ViewSession got = w.studioShell()->captureViewSession();
    QVERIFY2(got == want, qPrintable(describe(got) + " vs " + describe(want)));
    QCOMPARE(readStored(ws).sequence, before.sequence);  // restoring committed nothing
    QCOMPARE(readStored(ws).versions, before.versions);
    qInfo() << "restored view:" << describe(got);
}

void TestSessionViewRestore::fileProjectsKeepTheirOwnView() {
    QTemporaryDir d;
    const QString a = d.filePath("a.mgproj"), b = d.filePath("b.mgproj");
    QVERIFY(saveProject(a.toStdString(), song()).ok());
    QVERIFY(saveProject(b.toStdString(), song(3)).ok());
    shell::ViewSession want;
    {
        MainWindow w(opts(d.path()));
        w.resize(1600, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(!w.studioShell()->saveViewSession());  // untitled: nothing stored
        QVERIFY(w.openProject(a).ok());
        settle();
        want = distinctView(w);
        w.studioShell()->applyViewSession(want);
        // No explicit save: opening another file stores this one's view first (MG-404 T013).
        QVERIFY(w.openProject(b).ok());  // another file: its own (absent) view
        settle();
        QVERIFY(!(w.studioShell()->captureViewSession() == want));
    }
    // The settings never hold a file path.
    QFile f(d.filePath("settings.ini"));
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray ini = f.readAll();
    QVERIFY(!ini.contains("a.mgproj") && !ini.contains("b.mgproj"));
    QVERIFY(ini.contains("viewSession"));
    MainWindow w(opts(d.path()));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.openProject(a).ok());
    settle();
    const shell::ViewSession got = w.studioShell()->captureViewSession();
    QVERIFY2(got == want, qPrintable(describe(got) + " vs " + describe(want)));
}

void TestSessionViewRestore::damagedViewIsIgnored() {
    QTemporaryDir d;
    const QString ws = d.filePath("song.mgworkspace");
    shell::ViewSession current;
    {
        MainWindow w(opts(d.path(), ws));
        w.document()->setComposition(song(), "seed");
        (void)w.document()->revisionToken();  // stores pending edits
        auto* svc = w.document()->workspaceService();
        QVERIFY(svc);
        const std::string scope = shell::viewScopeForBranch(w.document()->bridge()->head().branch.id.str());
        QVERIFY(svc->setViewPreference(scope, std::string(shell::kViewSessionKey), "{\"v\":9,\"workspace\":\"edit\"}").ok());
        w.studioShell()->switchTo(Workspace::Analyze);
        current = w.studioShell()->captureViewSession();
        QVERIFY(!w.studioShell()->restoreViewSession());
        QVERIFY(w.studioShell()->lastViewMessage().contains(QStringLiteral("could not be read")));
        QVERIFY(w.studioShell()->captureViewSession() == current);  // nothing changed
    }
}

void TestSessionViewRestore::readOnlyWindowNeverWrites() {
    QTemporaryDir d, d2;
    const QString ws = d.filePath("shared.mgworkspace");
    MainWindow first(opts(d.path(), ws));
    first.resize(1600, 1000);
    first.show();
    QVERIFY(QTest::qWaitForWindowExposed(&first));
    first.document()->setComposition(song(), "seed");
    (void)first.document()->revisionToken();
    const shell::ViewSession want = distinctView(first);
    first.studioShell()->applyViewSession(want);
    QVERIFY(first.studioShell()->saveViewSession());
    const Stored s = readStored(ws);
    MainWindow second(opts(d2.path(), ws));
    second.resize(1600, 1000);
    second.show();
    QVERIFY(QTest::qWaitForWindowExposed(&second));
    settle();
    QVERIFY(second.document()->workspaceReadOnly());
    QCOMPARE(second.studioShell()->captureViewSession().workspace, want.workspace);  // restored read-only
    second.studioShell()->switchTo(Workspace::History);
    QVERIFY(!second.studioShell()->saveViewSession());  // never written
    QTest::qWait(1300);
    const Stored after = readStored(ws);
    // The second window's switch to History was never written (the first window may still store its own view).
    QVERIFY(after.view.has_value());
    QCOMPARE(shell::decodeViewSession(*after.view).value().workspace, Workspace::Edit);
    QCOMPARE(after.sequence, s.sequence);
}

void TestSessionViewRestore::missingTracksAreDropped() {
    QTemporaryDir d;
    const QString ws = d.filePath("song.mgworkspace");
    MainWindow w(opts(d.path(), ws));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "seed");
    (void)w.document()->revisionToken();  // stores pending edits
    settle();
    shell::ViewSession v = distinctView(w);
    v.hiddenTracks.push_back(999999);  // no such track
    v.activeTrack = 888888;            // no such track either
    w.studioShell()->applyViewSession(v);
    settle();
    const shell::ViewSession got = w.studioShell()->captureViewSession();
    QCOMPARE(got.hiddenTracks.size(), std::size_t(1));
    QVERIFY(got.activeTrack != 888888);
}

// Tracks have the same numbers in every song: a hidden one is shown again in the next song, and a project that has a view of
// its own gets that one.
void TestSessionViewRestore::anotherSongShowsAllTracks() {
    QTemporaryDir d;
    const QString a = d.filePath("a.mgproj"), b = d.filePath("b.mgproj");
    QVERIFY(saveProject(a.toStdString(), song()).ok());
    QVERIFY(saveProject(b.toStdString(), song(3)).ok());
    MainWindow w(opts(d.path()));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    const auto hidden = [&w] { return w.studioShell()->captureViewSession().hiddenTracks; };
    QVERIFY(w.openProject(a).ok());
    settle();
    w.studioShell()->applyViewSession(distinctView(w));
    settle();
    const std::vector<StableId> second = {w.document()->comp().tracks[1].id};
    QCOMPARE(hidden(), second);
    QVERIFY(w.openProject(b).ok());  // no view of its own
    settle();
    QVERIFY(hidden().empty());
    QVERIFY(w.openProject(a).ok());  // its own view is back
    settle();
    QCOMPARE(hidden(), second);
    const Composition other = song(3);
    QCOMPARE(other.tracks[1].id, second.front());
    w.document()->loadSong(other, "Import MIDI");
    settle();
    QVERIFY(hidden().empty());
    QVERIFY(w.document()->apply("rename", [](Composition& c) { c.tracks[0].name = "Lead"; return okStatus(); }));
    settle();
    QVERIFY(hidden().empty());  // no other part of the window still hides it
}

// The same in a song workspace, where every step is a stored version; also for an earlier version that is restored.
void TestSessionViewRestore::undoAcrossSongsInAWorkspace() {
    QTemporaryDir d;
    MainWindow w(opts(d.path(), d.filePath("song.mgworkspace")));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioDocument* doc = w.document();
    QVERIFY(doc->attached());
    const auto hidden = [&w] {
        settle();
        return w.studioShell()->captureViewSession().hiddenTracks.size();
    };
    const auto hide = [&] {
        w.studioShell()->applyViewSession(distinctView(w));
        return hidden();
    };
    doc->loadSong(song(), "Compose");
    const QString first = QString::fromStdString(doc->bridge()->head().revision.id.str());
    QCOMPARE(hide(), std::size_t(1));
    doc->loadSong(song(3), "Import MIDI");
    QCOMPARE(doc->comp().tracks.size(), std::size_t(3));
    QCOMPARE(hidden(), std::size_t(0));
    QCOMPARE(hide(), std::size_t(1));
    QVERIFY(doc->apply("rename", [](Composition& c) { c.title = "Renamed"; return okStatus(); }));
    doc->undo();
    QCOMPARE(hidden(), std::size_t(1));  // an ordinary undo
    doc->undo();
    QCOMPARE(doc->comp().tracks.size(), std::size_t(4));
    QCOMPARE(hidden(), std::size_t(0));
    QCOMPARE(hide(), std::size_t(1));
    doc->redo();
    QCOMPARE(doc->comp().tracks.size(), std::size_t(3));
    QCOMPARE(hidden(), std::size_t(0));
    QCOMPARE(hide(), std::size_t(1));
    QVERIFY(doc->restoreVersion(first));
    QCOMPARE(doc->comp().tracks.size(), std::size_t(4));
    QCOMPARE(hidden(), std::size_t(0));
}

// Each branch has its own stored view: a switch stores the one shown and brings back the other's hidden tracks, active track, zoom
// and scroll, so that the view stored next never goes over another branch's. The page shown stays.
void TestSessionViewRestore::eachBranchKeepsItsView() {
    QTemporaryDir d;
    const QString path = d.filePath("song.mgworkspace");
    shell::ViewSession onMain, onAlt;
    const auto same = [](const shell::ViewSession& a, const shell::ViewSession& b) {
        return a.hiddenTracks == b.hiddenTracks && a.activeTrack == b.activeTrack && a.zoomDen == b.zoomDen && a.scrollX == b.scrollX;
    };
    {
        MainWindow w(opts(d.path(), path));
        w.resize(1600, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.document()->setComposition(song(), "seed");
        (void)w.document()->revisionToken();
        QVERIFY(w.document()->workspaceService()->createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        settle();
        StudioShell* shell = w.studioShell();
        onMain = distinctView(w);
        onAlt = onMain;
        onAlt.hiddenTracks = {w.document()->comp().tracks[2].id};
        onAlt.activeTrack = w.document()->comp().tracks[0].id;
        onAlt.zoomDen = 4;
        onAlt.scrollX = 480;
        shell->applyViewSession(onMain);
        settle();
        QVERIFY(w.switchBranchInteractive("alt"));
        settle();
        shell->applyViewSession(onAlt);
        settle();
        shell->switchTo(Workspace::Arrange);
        QVERIFY(w.switchBranchInteractive("main"));
        settle();
        const shell::ViewSession got = shell->captureViewSession();
        QVERIFY2(same(got, onMain), qPrintable(describe(got) + " vs " + describe(onMain)));
        QVERIFY(got.workspace == Workspace::Arrange);
        w.close();
    }
    auto store = ws::SqliteWorkspaceStore::open((path + "/" + ws::kDatabaseFileName).toStdString());
    QVERIFY(store.ok());
    auto svc = ws::WorkspaceService::open(*store.value());
    QVERIFY(svc.ok());
    const auto stored = [&](const char* branch) {
        auto snap = svc->snapshot(branch);
        auto text = svc->viewPreference(shell::viewScopeForBranch(snap->branch.id.str()), std::string(shell::kViewSessionKey));
        auto view = shell::decodeViewSession(text.value().value_or(""));
        return view.ok() ? view.value() : shell::ViewSession{};
    };
    QVERIFY2(same(stored("main"), onMain), qPrintable(describe(stored("main"))));
    QVERIFY2(same(stored("alt"), onAlt), qPrintable(describe(stored("alt"))));
}

MG_QTEST_MAIN(test_session_view_restore, TestSessionViewRestore)
#include "test_session_view_restore.moc"
