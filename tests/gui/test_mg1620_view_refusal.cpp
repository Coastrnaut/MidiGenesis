// MG-1620 (CAP-0225 AC-2, studio window split): an oversized view is refused with the view message in the studio, once for
// the same view, and the song is still saved. Offscreen studio window (--shell=studio2) over an on-disk song workspace in
// a temporary folder; an independent read-only open of the workspace database is the oracle for what is stored.
// - a song of 258 tracks; the earlier view V1 (one hidden track) is saved;
// - 257 hidden tracks (over the 256-track limit): saving the view is refused, the status bar shows "The view of this song was
//   not saved (shell.view.too_large); the song itself is not affected." (the same words as shell::viewNotSavedMessage), the
//   stored view is still V1, and no version is added;
// - the periodic save of the same oversized view shows nothing again (once per view);
// - a song change after the refusal is saved: the history grows by exactly one version;
// - a different oversized view shows the message again;
// - the other cause: 256 hidden tracks, not over the track limit, whose long ids make the saved text longer than 4096
//   bytes: refused with the same message, once, the earlier view and the song kept.
// The studio also saves the view by itself, a second after the last view change. Under load that save can come before the
// test's own one, so the message is read from every text the status bar showed, and each case runs twice: with the test's
// save alone, and with a save of the same view before it (row "studio saved first").
#include "mg_test_main.h"
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/view_session.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Stored {
    std::uint64_t sequence = 0;
    std::size_t versions = 0;
    std::optional<std::string> view;
};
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
MainWindow::Options opts(const QString& dir, const QString& workspace) {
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
Composition wideSong(int tracks, StableId firstId = 1) {
    Composition c;
    c.nextId = firstId;
    c.title = "Wide view fixture";
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "Track " + std::to_string(t + 1);
        tr.channel = t % 16;
        tr.notes.push_back({c.allocateId(), Tick(t % 8) * 480, 240, 48 + (t % 24), 90});
        c.tracks.push_back(tr);
    }
    return c;
}
void settle() {
    for (int i = 0; i < 6; ++i) QCoreApplication::processEvents();
}
// Counts how often the status bar changed to `text` since the last reset.
struct Shown {
    QString text;
    int times = 0;
    Shown(QStatusBar* bar, const QString& t) : text(t) {
        QObject::connect(bar, &QStatusBar::messageChanged, &here, [this](const QString& m) { times += m == text ? 1 : 0; });
    }
    QObject here;
};
void saveOrders() {
    QTest::addColumn<bool>("studioSavedFirst");
    QTest::newRow("test's save alone") << false;
    QTest::newRow("studio saved first") << true;
}
}  // namespace

class TestMg1620ViewRefusal : public QObject {
    Q_OBJECT
private slots:
    void oversizedViewShownOnceSongSaved_data() { saveOrders(); }
    void oversizedViewShownOnceSongSaved();
    void longViewTextShownOnceSongSaved_data() { saveOrders(); }
    void longViewTextShownOnceSongSaved();
};

void TestMg1620ViewRefusal::oversizedViewShownOnceSongSaved() {
    QFETCH(bool, studioSavedFirst);
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString wsDir = d.filePath("song.mgworkspace");
    MainWindow w(opts(d.path(), wsDir));
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(wideSong(258), "seed");
    (void)w.document()->revisionToken();  // stores pending edits
    settle();
    StudioShell* sh = w.studioShell();
    QVERIFY(sh);
    const auto& tracks = w.document()->comp().tracks;
    QCOMPARE(int(tracks.size()), 258);

    // The earlier view V1: one hidden track.
    shell::ViewSession v1 = sh->captureViewSession();
    v1.hiddenTracks = {tracks[1].id};
    sh->applyViewSession(v1);
    settle();
    QVERIFY(sh->saveViewSession());
    const Stored s1 = readStored(wsDir);
    QVERIFY(s1.view.has_value());
    QVERIFY(s1.sequence > 0);

    // 257 hidden tracks: over the 256-track limit.
    shell::ViewSession wide = v1;
    wide.hiddenTracks.clear();
    for (int i = 0; i < 257; ++i) wide.hiddenTracks.push_back(tracks[std::size_t(i)].id);
    const QString want = QString::fromStdString(shell::viewNotSavedMessage("shell.view.too_large"));
    Shown shown(w.statusBar(), want);
    sh->applyViewSession(wide);
    if (studioSavedFirst) QVERIFY(!sh->saveViewSession());
    settle();
    QCOMPARE(int(sh->captureViewSession().hiddenTracks.size()), 257);
    w.statusBar()->clearMessage();
    QVERIFY(!sh->saveViewSession());
    QVERIFY2(shown.times >= 1, "the refusal was never shown in the status bar");
    QCOMPARE(sh->lastViewMessage(), want);
    const Stored s2 = readStored(wsDir);
    QCOMPARE(s2.view, s1.view);  // the earlier view stays
    QCOMPARE(s2.sequence, s1.sequence);  // no version
    QCOMPARE(s2.versions, s1.versions);

    // The same oversized view again (the periodic save): no second message.
    w.statusBar()->clearMessage();
    QVERIFY(!sh->saveViewSession());
    QCOMPARE(w.statusBar()->currentMessage(), QString());

    // A song change after the refusal is saved: exactly one more version.
    Composition c = w.document()->comp();
    c.tracks[257].notes.push_back({c.allocateId(), Tick(4) * 480, 240, 72, 90});
    w.document()->setComposition(c, "one more note");
    (void)w.document()->revisionToken();
    settle();
    const Stored s3 = readStored(wsDir);
    QCOMPARE(s3.versions, s1.versions + 1);
    QVERIFY(s3.sequence > s1.sequence);
    QCOMPARE(s3.view, s1.view);

    // A different oversized view is a new refusal: the message is shown again.
    shell::ViewSession wide2 = wide;
    wide2.hiddenTracks.clear();
    for (int i = 1; i <= 257; ++i) wide2.hiddenTracks.push_back(tracks[std::size_t(i)].id);  // track 0 shown, 1..257 hidden
    shown.times = 0;
    w.statusBar()->clearMessage();
    sh->applyViewSession(wide2);
    if (studioSavedFirst) QVERIFY(!sh->saveViewSession());
    settle();
    w.statusBar()->clearMessage();
    QVERIFY(!sh->saveViewSession());
    QVERIFY2(shown.times >= 1, "the refusal of the second view was never shown in the status bar");
    qInfo() << "view refused once per view, song saved:" << s3.versions << "versions";
    w.close();
}

void TestMg1620ViewRefusal::longViewTextShownOnceSongSaved() {
    QFETCH(bool, studioSavedFirst);
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const QString wsDir = d.filePath("song.mgworkspace");
    MainWindow w(opts(d.path(), wsDir));
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(wideSong(258, StableId(1000000000000000)), "seed");  // ids of 16 digits
    (void)w.document()->revisionToken();
    settle();
    StudioShell* sh = w.studioShell();
    QVERIFY(sh);
    const auto& tracks = w.document()->comp().tracks;
    QCOMPARE(int(tracks.size()), 258);
    shell::ViewSession v1 = sh->captureViewSession();
    v1.hiddenTracks = {tracks[1].id};
    sh->applyViewSession(v1);
    settle();
    QVERIFY(sh->saveViewSession());
    const Stored s1 = readStored(wsDir);
    QVERIFY(s1.view.has_value());

    shell::ViewSession full = v1;
    full.hiddenTracks.clear();
    for (std::size_t i = 0; i < shell::kViewSessionMaxTracks; ++i) full.hiddenTracks.push_back(tracks[i].id);
    const QString want = QString::fromStdString(shell::viewNotSavedMessage("shell.view.too_large"));
    Shown refusal(w.statusBar(), want);
    sh->applyViewSession(full);
    if (studioSavedFirst) QVERIFY(!sh->saveViewSession());
    settle();
    const shell::ViewSession shown = sh->captureViewSession();
    QCOMPARE(shown.hiddenTracks.size(), shell::kViewSessionMaxTracks);  // the track limit itself is kept
    const auto text = shell::encodeViewSession(shown);
    QVERIFY(!text.ok());
    QVERIFY2(text.error().message.find("4096 bytes") != std::string::npos, text.error().message.c_str());
    w.statusBar()->clearMessage();
    QVERIFY(!sh->saveViewSession());
    QVERIFY2(refusal.times >= 1, "the refusal was never shown in the status bar");
    const Stored s2 = readStored(wsDir);
    QCOMPARE(s2.view, s1.view);
    QCOMPARE(s2.versions, s1.versions);
    w.statusBar()->clearMessage();
    QVERIFY(!sh->saveViewSession());
    QCOMPARE(w.statusBar()->currentMessage(), QString());  // once for the same view

    Composition c = w.document()->comp();
    c.tracks[257].notes.push_back({c.allocateId(), Tick(4) * 480, 240, 72, 90});
    w.document()->setComposition(c, "one more note");
    (void)w.document()->revisionToken();
    settle();
    const Stored s3 = readStored(wsDir);
    QCOMPARE(s3.versions, s1.versions + 1);
    QCOMPARE(s3.view, s1.view);
    w.close();
}

MG_QTEST_MAIN(test_mg1620_view_refusal, TestMg1620ViewRefusal)
#include "test_mg1620_view_refusal.moc"
