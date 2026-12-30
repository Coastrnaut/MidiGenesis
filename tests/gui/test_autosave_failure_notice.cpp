// MG-3913: a failed classic autosave is shown once per failure streak in the status bar (never a dialog), the label
// autosaveStatusLabel says "Autosave failed" until the next good write, and a new streak shows the message again. The
// journal is pointed at a folder, which cannot be written as a file. Offscreen, scratch folders, nothing sent.
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QMessageBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/project.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song(int pitch) {
    Composition c;
    c.title = "Autosave";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestAutosaveFailureNotice : public QObject {
    Q_OBJECT
private slots:
    void failureShownOncePerStreak() {
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        MainWindow w(o);
        auto* label = w.findChild<QLabel*>("autosaveStatusLabel");
        QVERIFY(label);
        int failedMessages = 0;
        connect(w.statusBar(), &QStatusBar::messageChanged, this, [&](const QString& m) {
            if (m.startsWith("Autosave failed:")) ++failedMessages;
        });
        QVERIFY(QDir(d.path()).mkdir("folder"));
        w.document()->setJournalPath(d.filePath("folder"));  // a folder: the append cannot open it as a file
        for (int i = 0; i < 3; ++i) {
            w.document()->setComposition(song(60 + i), "edit");
            QVERIFY(!w.runAutosave().ok());
        }
        QCOMPARE(failedMessages, 1);
        QCOMPARE(label->text(), QString("Autosave failed"));
        QVERIFY(w.statusBar()->currentMessage().contains("not saved in the recovery journal"));
        QVERIFY(!QApplication::activeModalWidget());  // no dialog
        // FR-005: an autosave skipped because nothing changed (the song was saved with File > Save) neither starts nor
        // ends the streak: the label stays and no new message comes.
        {
            const Status saved = w.document()->save(d.filePath("song.mgproj"));
            QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
            QVERIFY(!w.document()->dirty());
            QVERIFY(w.runAutosave().ok());  // skipped: nothing changed
            QCOMPARE(failedMessages, 1);
            QCOMPARE(label->text(), QString("Autosave failed"));
        }
        // A good write ends the streak and clears the label.
        w.document()->setJournalPath(d.filePath("recovery.mgj"));
        w.document()->setComposition(song(70), "edit");
        QVERIFY(w.runAutosave().ok());
        QVERIFY(label->text().isEmpty());
        QVERIFY(!w.statusBar()->currentMessage().startsWith("Autosave failed:"));
        // A new failure is a new streak: the message comes again.
        w.document()->setJournalPath(d.filePath("folder"));
        w.document()->setComposition(song(71), "edit");
        QVERIFY(!w.runAutosave().ok());
        QCOMPARE(failedMessages, 2);
        QCOMPARE(label->text(), QString("Autosave failed"));
    }

    // MG-4922: a song too large for the journal is not protected; the person is told once, and the label stays.
    void tooLargeIsToldOnce() {
        struct Limit {
            explicit Limit(std::size_t bytes) { mg::setProjectFileLimitForTest(bytes); }
            ~Limit() { mg::setProjectFileLimitForTest(0); }
        };
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        MainWindow w(o);
        const auto notices = [&w] { return w.findChildren<QMessageBox*>("autosaveTooLargeNotice"); };
        auto* label = w.findChild<QLabel*>("autosaveStatusLabel");
        QVERIFY(label);
        w.document()->setComposition(song(60), "edit");
        QVERIFY(w.runAutosave().ok());
        QVERIFY(notices().isEmpty());
        {
            const Limit small(100);
            for (int i = 0; i < 3; ++i) {
                w.document()->setComposition(song(61 + i), "edit");
                const Status st = w.runAutosave();
                QVERIFY(!st.ok());
                QCOMPARE(st.error().code, std::string("journal.too_large"));
                QCOMPARE(notices().size(), i < 2 ? 1 : 0);  // closed after the second try: it does not come back
                QCOMPARE(label->text(), QString("Autosave off: the song is too large"));
                if (i == 0) {
                    QVERIFY(notices()[0]->isVisible() && !notices()[0]->isModal());
                    QVERIFY(notices()[0]->text().contains("not protected") && notices()[0]->text().contains("at most 0.1 MiB"));
                }
                if (i == 1) delete notices()[0];
            }
        }
        // The last state that did fit is still in the journal.
        const auto kept = mg::RecoveryJournal(w.document()->journalPath().toStdString()).recoverLatest();
        QVERIFY(kept.ok() && kept.value().tracks.size() == 1 && kept.value().tracks[0].notes[0].pitch == 60);
        w.document()->setComposition(song(70), "edit");
        QVERIFY(w.runAutosave().ok());
        QVERIFY(label->text().isEmpty());
        const Limit again(100);  // a new streak is told again
        w.document()->setComposition(song(71), "edit");
        QVERIFY(!w.runAutosave().ok());
        QCOMPARE(notices().size(), 1);
    }
};

MG_QTEST_MAIN(test_autosave_failure_notice, TestAutosaveFailureNotice)
#include "test_autosave_failure_notice.moc"
