// MG-1414 gui.album_panel.export_matches_cli: the album panel (offscreen) on a scratch song workspace lists the album's
// tracks in order and runs create, add track, order, check and export; then, with the project closed, the real
// `midigenesis_ws studio album export` writes the same bundle: the same file names, the same bytes and the same hashes
// in both manifests. No provider, no network.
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
};

MG_QTEST_MAIN(test_album_panel, TestAlbumPanel)
#include "test_album_panel.moc"
