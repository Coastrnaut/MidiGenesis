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
// MG-4262: the panel tells what the command tells about songs.
//  - engines: a run with a silent bass and one with a replaced bass name the part, the asked engine and what played instead; a
//    good run shows no notes and the status text of before; a text with a mistake is refused with the track's name.
//  - missing: a stored run whose second track has no song names it, with words instead of `tracks_missing`; the command gives
//    the same lists. No text can bring the panel's own run there, because each is compiled before the start, so the
//    test makes the run without that check.
//  - unreadable: when the panel cannot read the record of its run, it says that warnings may be missing.
// The composer headers come before every Qt header (album.h has a member named `slots`).
#include "midigenesis/composer/album_loop_view.h"
#include "midigenesis/composer/autonomous_album.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/workspace/request_journal.h"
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
    void enginesAreTold_data();
    void enginesAreTold();
    void missingTrackIsNamed();
    void unreadableRecordIsTold();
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
    for (const char* field : {"missing_tracks", "track_warnings"})  // MG-4262: only when there is something to say
        if (v.contains(field)) o[field] = v[field];
    return o;
}

// `studio auto album-status` of this run; empty (with a failed check) when it does not answer.
Json statusOfCommand(const QString& ws, const QString& project, int run) {
    int rc = 0;
    const QString out = runWs(ws, {QStringLiteral("studio"), QStringLiteral("auto"), QStringLiteral("album-status"), QStringLiteral("--project"),
                                   project, QStringLiteral("--album-run"), QString::number(run), QStringLiteral("--json")}, &rc);
    auto env = Json::parse(out.toStdString());
    if (rc != 0 || !env.ok()) return Json::object();
    return env.value()["result"];
}

// MG-4262: the songs of tests/cli/studio/auto_album/album_names_real_songs.cmake, eight bars with this bass.
std::string songText(const std::string& bass) {
    return "MGL 1\nCOMPOSITION \"One\"\nKEY G_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE }\nSECTION B 4 BARS { TYPE CHORUS }\n"
           "HARMONY main { G | Em | C | D }\nTRACK BASS { " + bass + " }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }\n";
}
const char* const kGoodBass = "ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3";
const char* const kBadSong = "MGL 1\nCOMPOSITION \"Bad\"\nKEY G_MAJOR\nSECTION A 4 BARS\nHARMONY main { H7 }\n";

// An album brief of a good song "First" and this second song "Second".
Json albumBrief(const std::string& second) {
    auto brief = Json::parse(R"js({"schema": "mg.auto.album_brief/1", "album": {"schema": "mg.album/1", "title": "Two", "concept": "made up",
        "bible": {"motifs": [], "harmonic_signature": "", "palette": [], "tempo_band": {"min": 60, "max": 180}, "keys": ["G major"]},
        "arc_template": "classic-v1", "margin": 0.05, "tracks": [
        {"id": "t1", "title": "First", "key": "G major", "tempo": 120, "energy": 0.5},
        {"id": "t2", "title": "Second", "key": "G major", "tempo": 120, "energy": 0.5}]}})js");
    if (!brief.ok()) return Json::object();
    Json out = brief.value();
    Json plans = Json::object();
    plans["t1"] = songText(kGoodBass);
    plans["t2"] = second;
    out["plans"] = plans;
    return out;
}

bool writeBrief(const QString& path, const std::string& second) {
    QFile f(path);
    const QByteArray text = QByteArray::fromStdString(albumBrief(second).dump());
    return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
}

QStringList textsOf(const QListWidget* list) {
    QStringList out;
    for (int i = 0; i < list->count(); ++i) out << list->item(i)->text();
    return out;
}

// The run of the panel, but without the check that every text compiles, so a bad text gives a track without a song.
Result<composer::AlbumRun> runUnchecked(ws::WorkspaceStore& store, const composer::AlbumRunOptions& options) {
    auto song = ws::WorkspaceService::open(store);
    if (!song.ok()) return song.error();
    orch::SessionService sessions(store);
    ws::RequestJournal journal(store);
    orch::AutonomousMode autonomy(song.value(), sessions, journal, ws::processIdGenerator());
    const orch::DecisionLog::Clock now = [] { return ws::utcNow(); };
    orch::DecisionLog log(store, ws::processIdGenerator(), now), trackLog(store, ws::processIdGenerator(), now);
    orch::AutonomyLoop loop(song.value(), sessions, autonomy);
    composer::AutonomousAlbum album(song.value(), sessions, autonomy, loop, &log, &trackLog);
    return album.run(options);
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

void TestAlbumLoopPanel::enginesAreTold_data() {
    QTest::addColumn<QString>("second");   // the second song of the album
    QTest::addColumn<QStringList>("told");  // what a note says; empty: no note
    QTest::addColumn<bool>("refused");
    QTest::newRow("silent") << QString::fromStdString(songText("ENGINE bass_root_fifth; ROLE BASS; REGISTER C#2..C#2"))
                            << QStringList{QStringLiteral("Track t2: BASS in section "), QStringLiteral("bass_root_fifth could not write it"), QStringLiteral("so it is silent")}
                            << false;
    QTest::newRow("replaced") << QString::fromStdString(songText("ENGINE bass_walking; ROLE BASS; REGISTER C2..G2"))
                              << QStringList{QStringLiteral("Track t2: BASS in section "), QStringLiteral("bass_walking could not write it"), QStringLiteral(" played")} << false;
    QTest::newRow("good") << QString::fromStdString(songText(kGoodBass)) << QStringList() << false;
    QTest::newRow("mistake") << QString::fromLatin1(kBadSong) << QStringList() << true;
}

void TestAlbumLoopPanel::enginesAreTold() {
    QFETCH(QString, second);
    QFETCH(QStringList, told);
    QFETCH(bool, refused);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString project = dir.path() + QStringLiteral("/p"), briefFile = dir.path() + QStringLiteral("/brief.json");
    QVERIFY(writeBrief(briefFile, second.toStdString()));
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(project).ok());
    auto* song = doc.workspaceService();
    QVERIFY(song);
    AlbumLoopPanel panel(song, doc.workerStoreFactory());
    QCOMPARE(panel.noteList()->accessibleName(), QStringLiteral("Missing songs and warnings"));
    QVERIFY(panel.noteList()->isHidden());
    panel.setBriefPath(briefFile);
    QSignalSpy done(&panel, &AlbumLoopPanel::finished);
    QVERIFY2(panel.start(), qPrintable(panel.statusText()));
    QVERIFY(done.wait(600000) || done.count() == 1);
    QCOMPARE(done.at(0).at(0).toBool(), !refused);
    const QStringList notes = textsOf(panel.noteList());
    if (refused) {
        QVERIFY2(panel.statusText().contains(QStringLiteral("track t2 \"Second\"")) && panel.statusText().contains(QStringLiteral("Nothing was written")),
                 qPrintable(panel.statusText()));
        QVERIFY(notes.isEmpty());
        return;
    }
    const auto album = ws::albumRecord(*song);
    QVERIFY(album.ok() && album.value().has_value());
    const QString before = QStringLiteral("Album run 1 finished: %1. Main is unchanged; the tracks are on draft branches. Album id: %2.")
                               .arg(panel.outcome(), QString::fromStdString(album.value()->albumId));
    QCOMPARE(panel.noteList()->isHidden(), told.isEmpty());
    if (told.isEmpty()) {
        QVERIFY(notes.isEmpty());
        QCOMPARE(panel.statusText(), before);
    } else {
        QVERIFY2(!notes.isEmpty(), "no note");
        for (const QString& part : told) QVERIFY2(notes.first().contains(part), qPrintable(notes.first()));
        QVERIFY2(notes.first().endsWith(QStringLiteral("[mgl.compile.engine_fallback]")), qPrintable(notes.first()));
        QVERIFY2(panel.statusText().startsWith(before) && panel.statusText().contains(QStringLiteral("Not every song is as its plan asks")), qPrintable(panel.statusText()));
    }
    const QString ws = qEnvironmentVariable("MG_WS");
    if (!ws.isEmpty())
        QCOMPARE(QString::fromStdString(comparable(statusOfCommand(ws, project, 1)).dump()), QString::fromStdString(comparable(panel.view()).dump()));
}

void TestAlbumLoopPanel::missingTrackIsNamed() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString project = dir.path() + QStringLiteral("/p");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(project).ok());
    auto* song = doc.workspaceService();
    QVERIFY(song);
    auto options = composer::albumRunOptionsFromBrief(albumBrief(kBadSong));
    QVERIFY2(options.ok(), options.ok() ? "" : options.error().message.c_str());
    options.value().stop.maxIterations = 2;
    auto run = runUnchecked(song->store(), options.value());
    QVERIFY2(run.ok(), run.ok() ? "" : run.error().message.c_str());
    QCOMPARE(QString::fromStdString(run.value().outcome), QStringLiteral("tracks_missing"));

    orch::SessionService sessions(song->store());
    orch::DecisionLog log(song->store(), ws::processIdGenerator(), {});
    auto fresh = ws::WorkspaceService::open(song->store());
    QVERIFY(fresh.ok());
    auto records = composer::albumRunRecords(fresh.value(), sessions, log, run.value().run);
    QVERIFY(records.ok());
    const Json view = composer::albumLoopView(records.value());
    QCOMPARE(QString::fromStdString(view["missing_tracks"].dump()), QString::fromStdString(run.value().toJson()["missing_tracks"].dump()));

    AlbumLoopPanel panel(song, doc.workerStoreFactory());
    panel.showView(view);
    const QStringList notes = textsOf(panel.noteList());
    QVERIFY2(notes.size() == 1, qPrintable(notes.join(QLatin1Char('\n'))));
    QVERIFY2(notes.first().startsWith(QStringLiteral("Track t2 \"Second\" has no song; the album is saved without it.")), qPrintable(notes.first()));
    QVERIFY(!panel.noteList()->isHidden());
    // The stored word is in no text of the panel; words stand for it.
    QStringList all = notes + textsOf(panel.decisionList()) + textsOf(panel.faultList()) + textsOf(panel.curveList());
    all << AlbumLoopPanel::outcomeText(QStringLiteral("tracks_missing"));
    QVERIFY2(!all.join(QLatin1Char('\n')).contains(QStringLiteral("tracks_missing")), qPrintable(all.join(QLatin1Char('\n'))));
    QVERIFY2(textsOf(panel.decisionList()).last().endsWith(QStringLiteral(": not every track has a song")), qPrintable(textsOf(panel.decisionList()).last()));
    QCOMPARE(AlbumLoopPanel::outcomeText(QStringLiteral("satisfied")), QStringLiteral("satisfied"));

    const QString ws = qEnvironmentVariable("MG_WS");
    if (!ws.isEmpty())
        QCOMPARE(QString::fromStdString(comparable(statusOfCommand(ws, project, run.value().run)).dump()), QString::fromStdString(comparable(view).dump()));
}

// The run goes to another project than the one the panel reads, so the panel finds no record of it.
void TestAlbumLoopPanel::unreadableRecordIsTold() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString briefFile = dir.path() + QStringLiteral("/brief.json");
    QVERIFY(writeBrief(briefFile, songText(kGoodBass)));
    StudioDocument shown, written;
    QVERIFY(shown.attachWorkspace(dir.path() + QStringLiteral("/shown")).ok());
    QVERIFY(written.attachWorkspace(dir.path() + QStringLiteral("/written")).ok());
    AlbumLoopPanel panel(shown.workspaceService(), written.workerStoreFactory());
    panel.setBriefPath(briefFile);
    QSignalSpy done(&panel, &AlbumLoopPanel::finished);
    QVERIFY2(panel.start(), qPrintable(panel.statusText()));
    QVERIFY(done.wait(600000) || done.count() == 1);
    QCOMPARE(done.at(0).at(0).toBool(), true);
    QVERIFY(panel.noteList()->isHidden());
    QVERIFY2(panel.statusText().endsWith(QStringLiteral("The record of the run cannot be read, so missing songs and warnings may not be shown.")), qPrintable(panel.statusText()));
}

MG_QTEST_MAIN(test_album_loop_panel, TestAlbumLoopPanel)
#include "test_album_loop_panel.moc"
