// MG-1074 first-song task path audit (Studio 2.0 shell, offscreen).
// - recordSurface: with MG1074_RECORD_SURFACE=<path> set, writes the Professional surface list (every named QAction,
//   every QDockWidget and every "objectName<TAB>shortcut" pair) to <path>; otherwise skipped.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

#include "mainwindow.h"
#include "midigenesis/shell/levels.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}

// The Professional surface: sorted, unique lines "action\t<name>", "dock\t<name>" and "shortcut\t<name>\t<key>".
QStringList professionalSurface(MainWindow& w) {
    QStringList lines;
    for (QAction* a : w.findChildren<QAction*>()) {
        if (a->objectName().isEmpty()) continue;
        lines << QStringLiteral("action\t%1").arg(a->objectName());
        for (const QKeySequence& k : a->shortcuts())
            if (!k.isEmpty()) lines << QStringLiteral("shortcut\t%1\t%2").arg(a->objectName(), k.toString(QKeySequence::PortableText));
    }
    for (QDockWidget* dk : w.findChildren<QDockWidget*>())
        if (!dk->objectName().isEmpty()) lines << QStringLiteral("dock\t%1").arg(dk->objectName());
    lines.removeDuplicates();
    std::sort(lines.begin(), lines.end());
    return lines;
}
}  // namespace

class TestFirstSongTaskPath : public QObject {
    Q_OBJECT
private slots:
    void recordSurface();
};

void TestFirstSongTaskPath::recordSurface() {
    const QByteArray target = qgetenv("MG1074_RECORD_SURFACE");
    if (target.isEmpty()) QSKIP("recording mode only (MG1074_RECORD_SURFACE unset)");
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.studioShell()->setLevel(Level::Professional));
    const QStringList lines = professionalSurface(w);
    QVERIFY(lines.size() > 50);
    QSaveFile f(QString::fromLocal8Bit(target));
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
    f.write(lines.join('\n').toUtf8() + '\n');
    QVERIFY(f.commit());
    qInfo("recorded %lld surface lines", static_cast<long long>(lines.size()));
}

MG_QTEST_MAIN(test_first_song_task_path, TestFirstSongTaskPath)
#include "test_first_song_task_path.moc"
