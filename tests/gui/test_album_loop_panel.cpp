// MG-1596 (CAP-0218 AC-3): the studio runs the autonomous album loop and shows its live anytime curve, decision log
// and fault counts, matching the CLI status for the same run. Offline provider only: nothing is sent.
//  - the panel runs an album brief on a worker thread and refreshes from the stored records while it runs and at the end;
//  - its final view equals composer::albumLoopView read through a fresh store connection, and, when MG_WS names the
//    midigenesis_ws binary (the registered backlog test), `studio auto album-status --album-run N` for the same run;
//  - the curve has one point per album_check record; main's head is unchanged;
//  - MG-4237: a run with the options this window gives keeps a repair that only flips the key estimate. The window runs
//    offline, so the flipping repair comes from the mock script of tests/orchestration/recheck/key_flip, with every other
//    option as the window set it. Control: the same run under estimate_v1 refuses that repair. Planted:
//    planted-4237-window-old-rule.patch (the window's line removed) turns the test red.
// The composer headers come before every Qt header (album.h has a member named `slots`).
#include "midigenesis/composer/album_loop_view.h"
#include "midigenesis/composer/autonomous_album.h"
#include "mg_test_main.h"
#include <QFile>
#include <QListWidget>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "album_loop_panel.h"
#include "document.h"
#include "midigenesis/orchestration/autonomy_log.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/album_record.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

class TestAlbumLoopPanel : public QObject {
    Q_OBJECT
private slots:
    void panelMatchesStoredRunAndCli();
    void badBriefWritesNothing();
    void keyFlipIsKeptAsInThisWindow();
};

namespace {
QString albums() { return QStringLiteral(MG_SOURCE_DIR "/tests/r6/autonomy/album/albums/"); }
QString fixtures() { return QStringLiteral(MG_SOURCE_DIR "/tests/fixtures/"); }

// Runs midigenesis_ws; returns stdout, sets rc.
QString runWs(const QString& ws, const QStringList& args, int* rc) {
    QProcess p;
    p.start(ws, args);
    if (!p.waitForFinished(600000)) {
        p.kill();
        *rc = -1;
        return {};
    }
    *rc = p.exitCode();
    return QString::fromUtf8(p.readAllStandardOutput());
}

// The fields both views carry (the CLI adds "run").
Json comparable(const Json& v) {
    Json o = Json::object();
    o["curve"] = v["curve"];
    o["decisions"] = v["decisions"];
    o["faults"] = v["faults"];
    o["outcome"] = v["outcome"];
    return o;
}
}  // namespace

void TestAlbumLoopPanel::panelMatchesStoredRunAndCli() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString project = dir.path() + QStringLiteral("/p");
    const QString ws = qEnvironmentVariable("MG_WS");
    int rc = 0;
    if (!ws.isEmpty()) {  // a real song on main, as the CLI album tests use
        const QString out = runWs(ws, {QStringLiteral("import"), fixtures() + QStringLiteral("r6/main/songs/main-01.mgl"),
                                       QStringLiteral("--into"), project, QStringLiteral("--json")}, &rc);
        QVERIFY2(rc == 0, qPrintable(out));
    }

    Json panelView;
    int panelRun = 0;
    std::string mainBefore, mainAfter;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(project).ok());
        auto* song = doc.workspaceService();
        QVERIFY(song);
        auto head = song->snapshot("main");
        QVERIFY(head.ok());
        mainBefore = head.value().revision.envelopeHash;

        AlbumLoopPanel panel(song, doc.workerStoreFactory());
        QCOMPARE(panel.curveList()->accessibleName(), QStringLiteral("Anytime curve"));
        QCOMPARE(panel.decisionList()->accessibleName(), QStringLiteral("Decision log"));
        QCOMPARE(panel.faultList()->accessibleName(), QStringLiteral("Fault counts"));
        panel.setBriefPath(albums() + QStringLiteral("seam-1-2.json"));
        panel.setRefreshIntervalMs(0);  // refresh on every event-loop pass, so a short offline run is still seen live
        QSignalSpy done(&panel, &AlbumLoopPanel::finished);
        QVERIFY2(panel.start(), qPrintable(panel.statusText()));
        QVERIFY(panel.running());
        QVERIFY(done.wait(600000) || done.count() == 1);
        QCOMPARE(done.at(0).at(0).toBool(), true);
        QVERIFY2(!panel.running(), qPrintable(panel.statusText()));
        // Refreshed from the stored records while running (timer) and once at the end.
        QVERIFY2(panel.refreshes() >= 2, qPrintable(QString::number(panel.refreshes())));
        panelView = panel.view();
        panelRun = panel.albumRun();
        QVERIFY(panelRun >= 1);
        QVERIFY(!panel.outcome().isEmpty());
        const auto album = ws::albumRecord(*song);  // MG-3038: the panel names the id the other places show
        QVERIFY(album.ok() && album.value().has_value());
        QVERIFY2(panel.statusText().contains(QStringLiteral("Album id: ") + QString::fromStdString(album.value()->albumId)), qPrintable(panel.statusText()));
        QCOMPARE(QString::fromStdString(panelView["outcome"].asString()), panel.outcome());
        QVERIFY(panelView["curve"].asArray().size() >= 1);
        QCOMPARE(panel.curveList()->count(), static_cast<int>(panelView["curve"].asArray().size()));
        QCOMPARE(panel.decisionList()->count(), static_cast<int>(panelView["decisions"].asArray().size()));

        // The same view from a fresh connection (the function the CLI uses).
        auto store = ws::SqliteWorkspaceStore::open((project + QStringLiteral("/") + QString::fromUtf8(ws::kDatabaseFileName)).toStdString());
        QVERIFY(store.ok());
        auto s2 = ws::WorkspaceService::open(*store.value());
        QVERIFY(s2.ok());
        orch::SessionService sessions(*store.value());
        orch::DecisionLog log(*store.value(), ws::processIdGenerator(), {});
        auto recs = composer::albumRunRecords(s2.value(), sessions, log, panelRun);
        QVERIFY(recs.ok());
        const Json fresh = composer::albumLoopView(recs.value());
        QCOMPARE(QString::fromStdString(comparable(fresh).dump()), QString::fromStdString(comparable(panelView).dump()));
        int checks = 0;
        for (const auto& r : recs.value()) checks += r.step["kind"].asString() == "album_check" ? 1 : 0;
        QCOMPARE(static_cast<int>(panelView["curve"].asArray().size()), checks);

        auto after = song->snapshot("main");
        QVERIFY(after.ok());
        mainAfter = after.value().revision.envelopeHash;
    }
    QCOMPARE(QString::fromStdString(mainAfter), QString::fromStdString(mainBefore));

    if (ws.isEmpty()) return;  // the plain GUI run stops here; the backlog test names the CLI
    const QString out = runWs(ws, {QStringLiteral("studio"), QStringLiteral("auto"), QStringLiteral("album-status"), QStringLiteral("--project"),
                                   project, QStringLiteral("--album-run"), QString::number(panelRun), QStringLiteral("--json")}, &rc);
    QVERIFY2(rc == 0, qPrintable(out));
    auto env = Json::parse(out.toStdString());
    QVERIFY2(env.ok(), qPrintable(out));
    const Json& cli = env.value()["result"];
    QCOMPARE(cli["run"].asInt(), static_cast<std::int64_t>(panelRun));
    QCOMPARE(QString::fromStdString(comparable(cli).dump()), QString::fromStdString(comparable(panelView).dump()));
    // An unknown album run is refused.
    runWs(ws, {QStringLiteral("studio"), QStringLiteral("auto"), QStringLiteral("album-status"), QStringLiteral("--project"), project,
               QStringLiteral("--album-run"), QStringLiteral("99"), QStringLiteral("--json")}, &rc);
    QCOMPARE(rc, 5);
}

void TestAlbumLoopPanel::badBriefWritesNothing() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    auto* song = doc.workspaceService();
    auto before = song->branches();
    QVERIFY(before.ok());
    AlbumLoopPanel panel(song, doc.workerStoreFactory());
    panel.setBriefPath(dir.path() + QStringLiteral("/missing.json"));
    QVERIFY(!panel.start());
    QVERIFY(panel.statusText().startsWith(QStringLiteral("Not started:")));
    QVERIFY(panel.statusText().contains(QStringLiteral("Nothing was written")));
    QVERIFY(!panel.running());
    auto after = song->branches();
    QVERIFY(after.ok());
    QCOMPARE(after.value().size(), before.value().size());
}

void TestAlbumLoopPanel::keyFlipIsKeptAsInThisWindow() {
    const QString flip = QStringLiteral(MG_SOURCE_DIR "/tests/orchestration/recheck/key_flip/");
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    composer::AlbumRunOptions window;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path() + QStringLiteral("/p")).ok());
        AlbumLoopPanel panel(doc.workspaceService(), doc.workerStoreFactory());
        QVERIFY(panel.runOptions() == nullptr);
        panel.setBriefPath(flip + QStringLiteral("album.json"));
        QSignalSpy done(&panel, &AlbumLoopPanel::finished);
        QVERIFY2(panel.start(), qPrintable(panel.statusText()));
        QVERIFY(done.wait(600000) || done.count() == 1);
        QVERIFY2(done.at(0).at(0).toBool(), qPrintable(panel.statusText()));
        QVERIFY(panel.runOptions() != nullptr);
        window = *panel.runOptions();
    }
    QFile f(flip + QStringLiteral("album.scripts.json"));
    QVERIFY(f.open(QIODevice::ReadOnly));
    auto j = Json::parse(f.readAll().toStdString());
    QVERIFY(j.ok());
    auto scripts = composer::albumScriptsFromJson(j.value());
    QVERIFY(scripts.ok());
    window.provider = "mock";
    window.mockScripts = scripts.value();

    // The number of repairs refused only because the key estimate flipped, and whether t2 was repaired at all.
    const auto refusedForTheKey = [](const composer::AlbumRunOptions& o, bool& repaired) -> int {
        ws::MemoryWorkspaceStore store;
        if (!ws::WorkspaceService::create(store, "Key flip").ok()) return -1;
        auto run = composer::runAlbumOnStore(store, o);
        if (!run.ok()) return -1;
        repaired = false;
        for (const auto& r : run.value().repairs) repaired = repaired || r.track == "t2";
        return static_cast<int>(run.value().keyHints.size());
    };
    bool repaired = false;
    composer::AlbumRunOptions old = window;
    old.keyRecheck = orch::KeyRecheckRule::EstimateV1;
    const int underTheOldRule = refusedForTheKey(old, repaired);
    QVERIFY2(repaired && underTheOldRule >= 1, qPrintable(QStringLiteral("the fixture must flip the estimate under the old rule: %1").arg(underTheOldRule)));
    const int inThisWindow = refusedForTheKey(window, repaired);
    QVERIFY(repaired);
    QVERIFY2(inThisWindow == 0, qPrintable(QStringLiteral("repairs refused only for the flipped key estimate: %1").arg(inThisWindow)));
}

MG_QTEST_MAIN(test_album_loop_panel, TestAlbumLoopPanel)
#include "test_album_loop_panel.moc"
