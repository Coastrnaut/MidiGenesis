// MG-2808 studio storage status (offscreen): with an attached song workspace the status bar label shows the injected
// free space and the newest saved version, moves to the next version after a save, warns in words once each time space
// becomes low (not again while low, again after recovering), hides without a workspace, has Tab focus and an accessible
// name, and reading never adds a version. The main window installs it beside the backup status.
#include "mg_test_main.h"
#include <QLabel>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "storage_status.h"
#include "midigenesis/workspace/health.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::uint64_t newestVersion(StudioDocument& doc) {
    const auto h = ws::assessHealth(doc.workspaceService(), ws::HealthFacts{});
    return h.lastCommit ? h.lastCommit->sequence : 0;
}
}  // namespace

class TestStorageStatus : public QObject {
    Q_OBJECT
private slots:
    void showsSpaceVersionAndWarnsOnce() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(d.filePath("song")).ok());
        std::optional<std::uint64_t> space = 12400000000ull;
        StorageStatusLabel label(&doc, nullptr, [&](const QString& folder) {
            Q_ASSERT(!folder.isEmpty());
            return space;
        });
        QSignalSpy warned(&label, &StorageStatusLabel::lowSpace);
        QVERIFY(!label.isHidden());
        QCOMPARE(label.focusPolicy(), Qt::TabFocus);
        const std::uint64_t v = newestVersion(doc);
        QVERIFY(label.text().startsWith("Space: 12.4 GB free, last saved "));
        QVERIFY2(label.text().endsWith(QString("(version %1)").arg(v)), qPrintable(label.text()));
        QCOMPARE(label.accessibleName(), "Storage: " + label.text());

        // Reading never writes: refreshes add no version.
        label.refresh();
        label.refresh();
        QCOMPARE(newestVersion(doc), v);

        // A save moves the version.
        Composition c = doc.comp();
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        c.tracks.push_back(t);
        QVERIFY(doc.apply("add track", [&](Composition& x) { x = c; return okStatus(); }));
        label.refresh();
        QVERIFY(newestVersion(doc) > v);
        QVERIFY2(label.text().endsWith(QString("(version %1)").arg(newestVersion(doc))), qPrintable(label.text()));

        // Low space: warned in words, once per crossing.
        space = 40000000ull;
        label.refresh();
        QVERIFY(label.low());
        QVERIFY(label.text().startsWith("Low space: 40.0 MB free (needs 64.0 MiB); saving will stop until space is freed."));
        QCOMPARE(warned.count(), 1);
        label.refresh();
        QCOMPARE(warned.count(), 1);
        QCOMPARE(label.property("mgStatusStepsAsideRank").toInt(), -1);  // MG-5359: a warning never makes room for a notice
        space = ws::kDefaultMinFreeBytes;  // at the margin: no warning
        label.refresh();
        QVERIFY(!label.low());
        QCOMPARE(label.property("mgStatusStepsAsideRank").toInt(), 1);
        QVERIFY(label.text().startsWith("Space: "));
        space = 1000ull;
        label.refresh();
        QCOMPARE(warned.count(), 2);
        // Unknown space is said, never shown as zero.
        space = std::nullopt;
        label.refresh();
        QVERIFY(label.text().startsWith("Space: free space unknown, last saved "));
    }

    void hiddenWithoutWorkspace() {
        StudioDocument doc;
        doc.setComposition(Composition{}, "load");
        StorageStatusLabel label(&doc, nullptr, [](const QString&) { return std::optional<std::uint64_t>(1); });
        QVERIFY(label.isHidden());
        QVERIFY(!label.low());
    }

    void installedOnTheStatusBar() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.workspaceDir = d.filePath("song");
        MainWindow w(o);
        auto* label = w.statusBar()->findChild<QLabel*>("storageStatusLabel");
        QVERIFY(label);
        QCOMPARE(label->focusPolicy(), Qt::TabFocus);
        QVERIFY(label->accessibleName().startsWith("Storage: "));
        QVERIFY(!label->text().contains('&'));  // no mnemonic, so no Alt shortcut
    }
};

MG_QTEST_MAIN(test_storage_status, TestStorageStatus)
#include "test_storage_status.moc"
