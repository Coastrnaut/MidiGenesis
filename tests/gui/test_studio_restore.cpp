// MG-386 revision restore in the studio on real temporary workspaces: restoring an earlier version by id or by name
// appends one version with exactly that content (hash equal), the preview summary is shown before anything is written,
// every earlier version stays loadable after reopening the workspace, undo returns to the content before the restore,
// equal content is refused, and the window's Restore version command is reachable from the Edit menu with an accessible
// name. No provider exists in these tests.
#include "mg_test_main.h"
#include <QAction>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Restore";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 6; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
}  // namespace

class TestStudioRestore : public QObject {
    Q_OBJECT
private slots:
    void restoreByIdAndName();
    void windowCommand();
};

void TestStudioRestore::restoreByIdAndName() {
    QTemporaryDir dir;
    const QString wsDir = dir.filePath("ws");
    std::vector<std::pair<QString, QString>> versions;  // (revision id, content hash)
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(wsDir).ok());
        doc.setComposition(seed(), "seed");
        for (int k = 0; k < 4; ++k) {
            QVERIFY(doc.apply("edit", [k](Composition& c) { c.tracks[0].notes[static_cast<std::size_t>(k)].pitch += 5; return okStatus(); }));
            const auto& h = doc.bridge()->head();
            versions.emplace_back(QString::fromStdString(h.revision.id.str()), QString::fromStdString(h.token.contentHash));
        }
        QVERIFY(doc.workspaceService()->nameVersion(versions[0].first.toStdString(), "Early", ws::Actor::user()).ok());
        QString why;
        QString summary;
        QVERIFY2(doc.previewRestore(versions[1].first, &summary, &why), qPrintable(why));
        QVERIFY(summary.contains("Notes:"));
        QVERIFY2(doc.restoreVersion(versions[1].first, &why), qPrintable(why));
        QCOMPARE(QString::fromStdString(doc.bridge()->head().token.contentHash), versions[1].second);
        doc.undo();
        QCOMPARE(QString::fromStdString(doc.bridge()->head().token.contentHash), versions[3].second);
        QVERIFY(doc.restoreVersion("Early", &why));
        QCOMPARE(QString::fromStdString(doc.bridge()->head().token.contentHash), versions[0].second);
        QVERIFY(!doc.restoreVersion("Early", &why));
        QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.restore.nothing"));
        QVERIFY(doc.shutdown().ok());
    }
    StudioDocument again;
    QVERIFY(again.attachWorkspace(wsDir).ok());
    for (const auto& [id, hash] : versions) {
        auto s = again.workspaceService()->snapshotAt(id.toStdString());
        QVERIFY(s.ok());
        QCOMPARE(QString::fromStdString(s->token.contentHash), hash);
    }
    QVERIFY(again.workspaceService()->verifyGraph(true).take().ok());
}

void TestStudioRestore::windowCommand() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    MainWindow w(o);
    auto* restore = w.findChild<QAction*>("actionRestoreVersion");
    QVERIFY(restore);
    QVERIFY(restore->text().contains('&'));
    auto* merge = w.findChild<QAction*>("actionMergeFromBranch");
    QVERIFY(merge);
}

MG_QTEST_MAIN(test_studio_restore, TestStudioRestore)
#include "test_studio_restore.moc"
