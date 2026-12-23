// MG-1414 gui.album_panel.export_matches_cli: the album panel (offscreen) on a scratch song workspace lists the album's
// tracks in order and runs create, add track, order, check and export; then, with the project closed, the real
// `midigenesis_ws studio album export` writes the same bundle: the same file names, the same bytes and the same hashes
// in both manifests. No provider, no network.
// MG-4154 gui.album_panel.song_values (reading b): a song at 114 BPM in a slot planned at 110 (the planted case FX-A2-F of
// tests/fixtures/album_stage/planted). The panel's list and the real `midigenesis_ws album show` give the song's 114 and
// name the plan's 110 and the difference; the panel's message after adding names it too. The same album stored in its form
// from before MG-4154 (no song values) shows the song's 114 read from its song and "plan unknown". Planted faults: the
// lines as they were shown before (the plan's 110 as the track's value) are rejected by the same checks.
// Before the Qt headers: Qt defines the word "slots", which album.h uses as a name.
#include "midigenesis/composer/album.h"
#include "midigenesis/workspace/album_store.h"

#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "album_panel.h"
#include "document.h"

#ifndef MG_WS_EXE
#error "MG_WS_EXE must name midigenesis_ws"
#endif
#ifndef MG_ALBUM_SONGS
#error "MG_ALBUM_SONGS must name the R6 main songs folder"
#endif

using namespace mg;
using namespace mg::gui;

namespace {

QByteArray readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// name -> sha256 from a result's "files" array ({name, sha256, ...}).
QMap<QString, QString> hashes(const QJsonArray& files) {
    QMap<QString, QString> out;
    for (const auto& v : files) out[v.toObject()["name"].toString()] = v.toObject()["sha256"].toString();
    return out;
}

// MG-4154: empty when a list line of track two gives the song's 114 BPM and names the planned 110 and that the tempo
// differs; `old`: the line of an album from before MG-4154, which gives the song's 114 and an unknown plan.
QString twoDefect(const QString& line, bool old) {
    if (!line.contains("song G major, 114 BPM")) return "the line does not give the song's 114 BPM: " + line;
    if (old) return line.contains("plan unknown") ? QString() : "an old album's line does not say the plan is unknown: " + line;
    if (!line.contains("planned G major, 110 BPM (tempo differs)")) return "the line does not name the planned 110 and the difference: " + line;
    return QString();
}

// The line of track two in `midigenesis_ws album show PROJECT` (text).
QString wsShowLine(const QString& project) {
    QProcess ws;
    ws.start(MG_WS_EXE, {"album", "show", project});
    if (!ws.waitForFinished(120000) || ws.exitCode() != 0) return "album show failed: " + QString::fromUtf8(ws.readAllStandardError());
    for (const auto& line : QString::fromUtf8(ws.readAllStandardOutput()).split('\n'))
        if (line.contains(" two \"")) return line;
    return "no line for track two";
}

}  // namespace

class TestAlbumPanel : public QObject {
    Q_OBJECT
private slots:
    void exportMatchesCli() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString project = tmp.filePath("ws");
        const QString viaPanel = tmp.filePath("panel-export");
        const QString viaCli = tmp.filePath("cli-export");
        QVERIFY(QDir().mkpath(viaPanel));
        QVERIFY(QDir().mkpath(viaCli));
        QJsonArray panelFiles;
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(project).ok());
            AlbumPanel panel(&doc, project);
            panel.show();
            QVERIFY(QTest::qWaitForWindowExposed(&panel));
            QVERIFY(namingDefects(&panel).isEmpty());
            QVERIFY(panel.trackIds().isEmpty());
            QVERIFY2(panel.createAlbum("Demo", "C_major,A_minor"), qPrintable(panel.message()));
            QVERIFY2(panel.addTrack(QString(MG_ALBUM_SONGS) + "/main-01.mgl", "one"), qPrintable(panel.message()));
            QVERIFY2(panel.addTrack(QString(MG_ALBUM_SONGS) + "/main-02.mgl", "two"), qPrintable(panel.message()));
            QCOMPARE(panel.trackIds(), QStringList({"one", "two"}));
            auto* list = panel.findChild<QListWidget*>("albumTrackList");
            QVERIFY(list && list->count() == 2 && list->item(0)->text().startsWith("1. "));
            QVERIFY2(panel.order(true), qPrintable(panel.message()));
            QCOMPARE(panel.trackIds().size(), 2);
            QVERIFY2(panel.check(), qPrintable(panel.message()));
            QVERIFY(panel.message().contains("Album check:"));
            QVERIFY2(panel.exportTo(viaPanel), qPrintable(panel.message()));
            const auto doc0 = QJsonDocument::fromJson(QByteArray::fromStdString(panel.lastResult().dump()));
            panelFiles = doc0.object()["result"].toObject()["files"].toArray();
            QVERIFY(!panelFiles.isEmpty());
            // A refusal is shown, not thrown: exporting into the project folder is refused by the command.
            QVERIFY(!panel.exportTo(project));
            QVERIFY(panel.message().contains("refused"));
        }
        // The project is closed; the CLI exports the same album.
        QProcess ws;
        ws.start(MG_WS_EXE, {"studio", "album", "export", "--project", project, "--out", viaCli, "--json"});
        QVERIFY(ws.waitForFinished(120000));
        QVERIFY2(ws.exitCode() == 0, ws.readAllStandardError().constData());
        const auto cli = QJsonDocument::fromJson(ws.readAllStandardOutput()).object();
        const QJsonArray cliFiles = cli["result"].toObject()["files"].toArray();
        QCOMPARE(hashes(cliFiles), hashes(panelFiles));
        const QStringList a = QDir(viaPanel).entryList(QDir::Files, QDir::Name);
        const QStringList b = QDir(viaCli).entryList(QDir::Files, QDir::Name);
        QCOMPARE(a, b);
        int compared = 0;
        for (const auto& name : a) {
            if (name == "album.export.manifest.json") continue;  // the export record; its file list is compared above
            QCOMPARE(readAll(viaPanel + "/" + name), readAll(viaCli + "/" + name));
            ++compared;
        }
        QVERIFY(compared >= 4);  // one .mid and one .mgl per track at least
    }

    void songValues() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString project = tmp.filePath("ws");
        const QString planted = QString(MG_ALBUM_SONGS) + "/../../../album_stage/planted";
        {
            StudioDocument doc;  // creates the workspace
            QVERIFY(doc.attachWorkspace(project).ok());
        }
        QProcess create;
        create.start(MG_WS_EXE, {"studio", "album", "create", "--project", project, "--file", planted + "/album.json", "--json"});
        QVERIFY(create.waitForFinished(120000));
        QVERIFY2(create.exitCode() == 0, create.readAllStandardError().constData());
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(project).ok());
            AlbumPanel panel(&doc, project);
            QVERIFY2(panel.addTrack(planted + "/two-4-bpm-fast.mgl", "two"), qPrintable(panel.message()));
            QVERIFY2(panel.message().contains("planned G major 110") && panel.message().contains("song G major 114") &&
                         panel.message().contains("differs: tempo"),
                     qPrintable(panel.message()));
            auto* list = panel.findChild<QListWidget*>("albumTrackList");
            QVERIFY(list && list->count() == 4);
            const QString line = list->item(1)->text();
            QVERIFY2(twoDefect(line, false).isEmpty(), qPrintable(twoDefect(line, false)));
            // Planted: the line as the panel showed it before (the plan's key and tempo as the track's).
            QVERIFY(!twoDefect("2. Planted Two (two): G major, 110 BPM, unassigned", false).isEmpty());
        }
        const QString shown = wsShowLine(project);
        QVERIFY2(twoDefect(shown, false).isEmpty(), qPrintable(twoDefect(shown, false)));
        // Planted: the line as `album show` printed it before.
        QVERIFY(!twoDefect("  2. two \"Planted Two\" [unassigned] G major, 110 BPM, song brn_x", false).isEmpty());
        {  // the same album in its form from before MG-4154: no song values stored
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(project).ok());
            ws::AlbumService albums(*doc.workspaceService());
            auto head = albums.head();
            QVERIFY(head.ok() && head.value());
            album::Album old = head.value()->album;
            for (auto& t : old.tracks) t.song.reset();
            QVERIFY(albums.commit(old, head.value()->token(), "the album in its old form", ws::Actor::user()).ok());
            AlbumPanel panel(&doc, project);
            auto* list = panel.findChild<QListWidget*>("albumTrackList");
            QVERIFY(list && list->count() == 4);
            const QString line = list->item(1)->text();
            QVERIFY2(twoDefect(line, true).isEmpty(), qPrintable(twoDefect(line, true)));
            // Planted: the stored values taken for the song's (the rule of `album stage` for old albums, here a plan).
            const QString mixed = QString::fromStdString(album::trackValuesText(album::planEntry(old.tracks[1])));
            QVERIFY2(!twoDefect(mixed, true).isEmpty(), qPrintable(mixed));
        }
        const QString oldShown = wsShowLine(project);
        QVERIFY2(twoDefect(oldShown, true).isEmpty(), qPrintable(twoDefect(oldShown, true)));
    }
};

MG_QTEST_MAIN(test_album_panel, TestAlbumPanel)
#include "test_album_panel.moc"
