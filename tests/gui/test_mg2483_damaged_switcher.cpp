// MG-2483 (R8-210, extends MG-393), FR-005: a damaged saved workspace in the window itself, offscreen: the notice stands in
// the status bar before any song opens, the damaged text is replaced by the fallback, a song opens afterwards into the
// workspace that the person chose, and the next start says nothing.
#include "mg_test_main.h"
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Workspace;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
QString stored(QTemporaryDir& d) {
    return QSettings(d.filePath("settings.ini"), QSettings::IniFormat).value("shell/workspace").toString();
}
Composition song() {
    Composition c;
    c.title = "Opened later";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMg2483DamagedSwitcher : public QObject {
    Q_OBJECT
private slots:
    void noticeThenSongOpens_data() {
        QTest::addColumn<QString>("damaged");
        QTest::newRow("unknown name") << "mixer";
        QTest::newRow("wrong case") << "Arrange";
        QTest::newRow("number") << "3";
        QTest::newRow("300 characters") << QString(300, 'a');
        QTest::newRow("control character") << "arrange\n";
    }
    void noticeThenSongOpens() {
        QFETCH(QString, damaged);
        const QString notice = QStringLiteral("The saved workspace was not recognised; showing Compose.");
        QTemporaryDir d;
        {
            QSettings st(d.filePath("settings.ini"), QSettings::IniFormat);
            st.setValue("shell/workspace", damaged);
        }
        {
            MainWindow w(opts(d));
            QCOMPARE(w.studioShell()->workspace(), Workspace::Compose);
            QCOMPARE(w.statusBar()->currentMessage(), notice);
            QVERIFY(w.studioShell()->switchTo(Workspace::Arrange));
            QSignalSpy messages(w.statusBar(), &QStatusBar::messageChanged);
            w.document()->setComposition(song(), "opened");
            QCoreApplication::processEvents();
            QCOMPARE(w.studioShell()->workspace(), Workspace::Arrange);
            for (const auto& m : messages) QVERIFY(m.at(0).toString() != notice);  // said once
            QVERIFY(w.document()->comp().metadata.count("shell/workspace") == 0);
            QVERIFY(w.studioShell()->switchTo(Workspace::Compose));
        }
        QCOMPARE(stored(d), QStringLiteral("compose"));
        MainWindow again(opts(d));
        QVERIFY(again.statusBar()->currentMessage() != notice);
    }
    void fallbackReplacesTheDamagedText() {
        QTemporaryDir d;
        {
            QSettings st(d.filePath("settings.ini"), QSettings::IniFormat);
            st.setValue("shell/workspace", "mixer");
        }
        { MainWindow w(opts(d)); }  // nothing chosen by the person
        QCOMPARE(stored(d), QStringLiteral("compose"));
    }
};

MG_QTEST_MAIN(test_mg2483_damaged_switcher, TestMg2483DamagedSwitcher)
#include "test_mg2483_damaged_switcher.moc"
