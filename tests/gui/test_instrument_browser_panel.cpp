// MG-515 studio instrument browser (offscreen, logical playback, no device): search, accessible controls, pitch
// audition through the shared transport with no stuck notes, and the track instrument change as one undo step that
// respects locks and the percussion channel.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

#include "instrument_browser.h"
#include "mainwindow.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.channel = 0; lead.program = 0; lead.role = TrackRole::Lead;
    lead.notes.push_back({c.allocateId(), 0, 480, 64, 90});
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.channel = 9; drums.role = TrackRole::Drums;
    drums.notes.push_back({c.allocateId(), 0, 120, 36, 100});
    c.tracks = {lead, drums};
    return c;
}
bool nextReadSilent(qt::TransportService* t) {
    QByteArray buf(8192, '\x7f');
    t->player()->source()->read(buf.data(), buf.size());
    return std::all_of(buf.begin(), buf.end(), [](char ch) { return ch == 0; });
}
}  // namespace

class TestInstrumentBrowserPanel : public QObject {
    Q_OBJECT
private slots:
    void dockSearchAndAccessibleNames() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* dock = w.findChild<QDockWidget*>("instrumentBrowserDock");
        QVERIFY(dock);
        QVERIFY(!dock->accessibleName().isEmpty());
        auto* b = w.instrumentBrowser();
        QVERIFY(b);
        for (const char* n : {"instrumentSearch", "instrumentFamily", "instrumentResults", "instrumentPreviewPitch", "instrumentPreviewPitchButton",
                              "instrumentStopPreview", "instrumentTrack", "instrumentSetTrack", "instrumentBrowserStatus"}) {
            auto* wdg = b->findChild<QWidget*>(n);
            QVERIFY2(wdg, n);
            QVERIFY2((!wdg->accessibleName().isEmpty() || !wdg->accessibleDescription().isEmpty()), n);  // MG-529: status labels speak live text; caption in the description
        }
        QCOMPARE(b->resultCount(), 128);
        b->setQuery("sax");
        QCOMPARE(b->resultCount(), 4);
        b->setFamily(0);
        QCOMPARE(b->resultCount(), 0);
        b->setFamily(-1);
        b->setQuery("41");
        QCOMPARE(b->resultCount(), 1);
        QCOMPARE(b->selectedProgram(), 40);  // Violin
        dock->hide();
        auto* show = w.findChild<QAction*>("actionInstrumentBrowser");
        QVERIFY(show);
        show->trigger();
        QVERIFY(!dock->isHidden());
    }

    void pitchAuditionNeverSticks() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        auto* b = w.instrumentBrowser();
        auto* t = w.transport();
        b->setQuery("violin");
        QVERIFY(b->selectProgram(40));
        // Song plays, then an audition takes the transport (the song is preempted, nothing of it keeps sounding).
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(t->isOwner(transport::TransportOwner::Song));
        QVERIFY(b->previewPitch(67));
        QVERIFY(t->isOwner(transport::TransportOwner::InstrumentPreview));
        QVERIFY(t->isPlaying());
        const double oneNote = t->player()->duration();
        // Rapid auditions on many pitches never accumulate: each replaces the previous one-note render.
        for (int p = 40; p < 80; p += 2) QVERIFY(b->previewPitch(p));
        QCOMPARE(b->previewCount(), 21);
        QVERIFY(std::abs(t->player()->duration() - oneNote) < 0.05);
        b->stopPreview();
        QVERIFY(!t->isPlaying());
        QVERIFY(nextReadSilent(t));
        // Left to play out, the audition ends by itself in silence.
        QVERIFY(b->previewPitch(60));
        QByteArray all(int(t->player()->duration() * 44100 * 4) + 8192, 0);
        t->player()->source()->read(all.data(), all.size());
        QVERIFY(!t->isPlaying());
        QVERIFY(nextReadSilent(t));
        // Another owner silences an audition in progress and the browser is told.
        QVERIFY(b->previewPitch(72));
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(t->isOwner(transport::TransportOwner::Song));
        QVERIFY(b->statusText().contains("another source took over"));
        w.findChild<QAction*>("actionStop")->trigger();
        QVERIFY(nextReadSilent(t));
        // A stop from the browser does not stop a song it does not own.
        w.findChild<QAction*>("actionPlay")->trigger();
        b->stopPreview();
        QVERIFY(t->isPlaying());
        w.findChild<QAction*>("actionStop")->trigger();
    }

    void setTrackInstrumentIsOneUndoStep() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        auto* b = w.instrumentBrowser();
        auto* track = b->findChild<QComboBox*>("instrumentTrack");
        QCOMPARE(track->count(), 2);
        track->setCurrentIndex(0);
        b->setQuery("cello");
        QVERIFY(b->selectProgram(42));
        const Composition before = w.document()->comp();
        QVERIFY(b->applyToTrack());
        QCOMPARE(w.document()->comp().tracks[0].program, 42);
        QCOMPARE(w.document()->comp().tracks[1], before.tracks[1]);  // nothing else changed
        w.document()->undo();                                         // exactly one undo step
        QCOMPARE(w.document()->comp().tracks, before.tracks);
        w.document()->redo();
        QCOMPARE(w.document()->comp().tracks[0].program, 42);
        // Percussion channel: refused with a reason, no change.
        track->setCurrentIndex(1);
        QString err;
        QVERIFY(!b->applyToTrack(&err));
        QVERIFY(err.contains("percussion"));
        // Locked track: refused, no change.
        auto c = w.document()->comp();
        c.tracks[0].locked = true;
        w.document()->setComposition(c, "lock");
        track->setCurrentIndex(0);
        b->setQuery("flute");
        QVERIFY(b->selectProgram(73));
        QVERIFY(!b->applyToTrack(&err));
        QVERIFY(err.contains("locked"));
        QCOMPARE(w.document()->comp().tracks[0].program, 42);
        // The browser's own change invalidated the song in the transport (stale material is never played).
        c.tracks[0].locked = false;
        w.document()->setComposition(c, "unlock");
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(b->applyToTrack());
        QVERIFY(!w.transport()->isPlaying());
        QVERIFY(w.transport()->snapshot().stale);
    }
};

MG_QTEST_MAIN(test_instrument_browser_panel, TestInstrumentBrowserPanel)
#include "test_instrument_browser_panel.moc"
