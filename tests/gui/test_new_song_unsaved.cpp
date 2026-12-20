// MG-1672 (CAP-0240 AC-1): File > New on a song with unsaved changes (not in a song workspace) asks Save, Discard or
// Cancel before anything changes; a clean song starts the new song at once (offscreen).
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "mainwindow.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
Composition piece(int notes) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int n = 0; n < notes; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + n % 12, 90});
    c.tracks.push_back(t);
    return c;
}
QByteArray bytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void addNote(StudioDocument* doc) {  // one unsaved edit
    QVERIFY(doc->apply("edit", [](Composition& c) {
        c.tracks[0].notes.push_back({c.allocateId(), Tick(c.tracks[0].notes.size()) * 480, 400, 72, 100});
        return okStatus();
    }));
}
}  // namespace

class TestNewSongUnsaved : public QObject {
    Q_OBJECT
private slots:
    void newSongAsksToSave() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* doc = w.document();
        auto* actionNew = w.findChild<QAction*>("actionNew");
        QVERIFY(actionNew);
        int asked = 0;
        int answer = 2;
        w.setNewSongDecider([&] { ++asked; return answer; });
        const QString file = d.filePath("song.mgproj");

        // A clean song: no question, the new song starts at once.
        doc->setComposition(piece(4), "test");
        QVERIFY(w.saveProjectAs(file).ok());
        QVERIFY(!doc->dirty());
        actionNew->trigger();
        QCOMPARE(asked, 0);
        QVERIFY(doc->comp().tracks.empty());

        // A dirty song, Cancel: asked once, nothing changes.
        doc->setComposition(piece(4), "test");
        QVERIFY(w.saveProjectAs(file).ok());
        addNote(doc);
        QVERIFY(doc->dirty());
        const QByteArray saved = bytes(file);
        answer = 2;
        actionNew->trigger();
        QCOMPARE(asked, 1);
        QCOMPARE(doc->comp().tracks.size(), std::size_t(1));
        QCOMPARE(doc->comp().tracks[0].notes.size(), std::size_t(5));
        QVERIFY(doc->dirty());
        QCOMPARE(bytes(file), saved);
        QCOMPARE(w.statusBar()->currentMessage(), QString("Nothing changed: the song is as it was."));

        // Discard: the empty song starts and Undo brings the earlier song back.
        answer = 1;
        actionNew->trigger();
        QCOMPARE(asked, 2);
        QVERIFY(doc->comp().tracks.empty());
        QCOMPARE(bytes(file), saved);
        doc->undo();
        QCOMPARE(doc->comp().tracks.size(), std::size_t(1));
        QCOMPARE(doc->comp().tracks[0].notes.size(), std::size_t(5));

        // Save that fails (no file chosen for an untitled song): nothing changes.
        doc->setComposition(piece(3), "untitled");
        doc->detachPath();
        QVERIFY(doc->dirty());
        w.setSavePathProvider([] { return QString(); });
        answer = 0;
        actionNew->trigger();
        QCOMPARE(asked, 3);
        QCOMPARE(doc->comp().tracks.size(), std::size_t(1));
        QVERIFY(doc->dirty());
        QCOMPARE(w.statusBar()->currentMessage(), QString("Nothing changed: the song is as it was."));

        // Save that succeeds: the changes reach the file, then the empty song starts.
        doc->setComposition(piece(4), "test");
        QVERIFY(w.saveProjectAs(file).ok());
        addNote(doc);
        const QByteArray before = bytes(file);
        answer = 0;
        actionNew->trigger();
        QCOMPARE(asked, 4);
        QVERIFY(doc->comp().tracks.empty());
        QVERIFY(bytes(file) != before);
    }

    // The default question: Save is the default button and Escape answers Cancel (FR-006).
    void defaultQuestionEscapeCancels() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* doc = w.document();
        doc->setComposition(piece(4), "test");
        QVERIFY(doc->dirty());
        bool seen = false;
        bool saveDefault = false;
        QTimer poll;
        poll.setInterval(20);
        QObject::connect(&poll, &QTimer::timeout, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box->objectName() != QLatin1String("newSongUnsavedBox") || seen) return;
            seen = true;  // one Escape only: on macOS it answers by animateClick (a timer) that a repeated key restarts
            saveDefault = static_cast<QAbstractButton*>(box->defaultButton()) == box->button(QMessageBox::Save);
            QTest::keyClick(box, Qt::Key_Escape);
        });
        poll.start();
        w.findChild<QAction*>("actionNew")->trigger();
        poll.stop();
        QVERIFY(seen);
        QVERIFY(saveDefault);
        QCOMPARE(doc->comp().tracks.size(), std::size_t(1));
        QVERIFY(doc->dirty());
    }
};

MG_QTEST_MAIN(test_new_song_unsaved, TestNewSongUnsaved)
#include "test_new_song_unsaved.moc"
