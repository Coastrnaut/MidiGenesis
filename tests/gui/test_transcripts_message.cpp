// MG-4283: Tools > Transcripts says where the transcript settings are, and the panel and the group it names exist.
#include "mg_test_main.h"
#include <QAction>
#include <QGroupBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"

using namespace mg::gui;

class TestTranscriptsMessage : public QObject {
    Q_OBJECT
private slots:
    void theMessageNamesARealPlace() {
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        MainWindow w(o);
        w.show();
        auto* transcripts = w.findChild<QAction*>("actionTranscriptControls");
        QVERIFY(transcripts);
        transcripts->trigger();
        const QString said = w.statusBar()->currentMessage();
        QVERIFY2(said.startsWith("No song is open. A song keeps transcripts of its AI requests only when you switched them on: open the song, then choose Tools > Transcripts."), qPrintable(said));
        QVERIFY2(said.contains("View > Panels > Provider studio") && said.contains("\"Transcripts and sharing\""), qPrintable(said));

        auto* panel = w.findChild<QAction*>("actionShowProviderStudio");
        QVERIFY(panel);
        QCOMPARE(panel->text().remove('&'), QStringLiteral("Provider studio"));
        panel->trigger();
        bool group = false;
        for (const auto* box : w.findChildren<QGroupBox*>()) group = group || box->title().remove('&') == QLatin1String("Transcripts and sharing");
        QVERIFY2(group, "no group \"Transcripts and sharing\"");
    }
};

MG_QTEST_MAIN(test_transcripts_message, TestTranscriptsMessage)
#include "test_transcripts_message.moc"
