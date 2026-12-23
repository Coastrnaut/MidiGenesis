// MG-516 studio track mixer (offscreen, logical playback): song values are one undo step each and reach the score;
// preview-only values never touch the document; the state column explains solo/mute in words; the main transport
// renders the preview mix and is invalidated by preview changes.
#include "mg_test_main.h"
#include <QAction>
#include <QDockWidget>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "track_mixer.h"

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
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    for (int i = 0; i < 3; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = std::string("Track") + char('A' + i);
        t.channel = i;
        for (int n = 0; n < 8; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + i * 5, 90});
        c.tracks.push_back(t);
    }
    return c;
}
int undoDepth(StudioDocument* doc) {  // number of available undo steps (restored afterwards)
    int n = 0;
    while (doc->canUndo()) { doc->undo(); ++n; }
    for (int i = 0; i < n; ++i) doc->redo();
    return n;
}
}  // namespace

class TestTrackMixer : public QObject {
    Q_OBJECT
private slots:
    void dockNamesAndLegend() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* dock = w.findChild<QDockWidget*>("trackMixerDock");
        QVERIFY(dock);
        QVERIFY(!dock->accessibleName().isEmpty());
        auto* m = w.trackMixer();
        QVERIFY(m);
        for (const char* n : {"mixerLegend", "mixerTable", "mixerResetPreview", "mixerStatus"}) {
            auto* wdg = m->findChild<QWidget*>(n);
            QVERIFY2(wdg && (!wdg->accessibleName().isEmpty() || !wdg->accessibleDescription().isEmpty()), n);  // MG-529 label policy
        }
        const QString legend = m->findChild<QLabel*>("mixerLegend")->text();
        QVERIFY(legend.contains("exported MIDI"));
        QVERIFY(legend.contains("never exported"));
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        QCOMPARE(m->table()->rowCount(), 3);
        int unnamed = 0;  // every per-row control is named for assistive technology
        for (int r = 0; r < 3; ++r)
            for (int col : {TrackMixerPanel::Mute, TrackMixerPanel::Solo, TrackMixerPanel::Volume, TrackMixerPanel::Pan, TrackMixerPanel::Trim,
                            TrackMixerPanel::PreviewMute})
                unnamed += m->table()->cellWidget(r, col)->accessibleName().isEmpty();
        QCOMPARE(unnamed, 0);
        dock->hide();
        w.findChild<QAction*>("actionTrackMixer")->trigger();
        QVERIFY(!dock->isHidden());
    }

    void songValuesAreOneUndoStepEach() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        auto* m = w.trackMixer();
        auto* doc = w.document();
        const auto ids = std::vector<StableId>{doc->comp().tracks[0].id, doc->comp().tracks[1].id, doc->comp().tracks[2].id};
        const int base = undoDepth(doc);
        QVERIFY(m->setSolo(ids[1], true));
        QCOMPARE(undoDepth(doc), base + 1);
        QCOMPARE(m->stateText(ids[0]), QString("Silent: another track is soloed"));
        QCOMPARE(m->stateText(ids[1]), QString("Audible"));
        QVERIFY(m->setSolo(ids[2], true));  // solos combine
        QCOMPARE(m->stateText(ids[2]), QString("Audible"));
        QVERIFY(m->setMute(ids[2], true));  // mute wins over solo
        QCOMPARE(m->stateText(ids[2]), QString("Silent: muted"));
        QVERIFY(m->setMidiVolume(ids[0], 100));
        QVERIFY(m->setMidiPan(ids[0], 20));
        QCOMPARE(undoDepth(doc), base + 5);
        QCOMPARE(exporter::midiVolumeOf(doc->comp().tracks[0]), 100);
        doc->undo();
        QCOMPARE(exporter::midiPanOf(doc->comp().tracks[0]), -1);
        QCOMPARE(exporter::midiVolumeOf(doc->comp().tracks[0]), 100);
    }

    void lockedTrack_data() {
        QTest::addColumn<bool>("folder");
        QTest::newRow("classic song") << false;
        QTest::newRow("song folder, stored after 500 ms") << true;
    }

    // MG-3938: a locked track refuses its MIDI values with a reason and can be muted and played solo, in both kinds of song.
    void lockedTrack() {
        QFETCH(bool, folder);
        QTemporaryDir d;
        auto o = opts(d);
        if (folder) o.workspaceDir = d.filePath("mixer.mgworkspace");
        MainWindow w(o);
        auto* m = w.trackMixer();
        auto* doc = w.document();
        QCOMPARE(doc->attached(), folder);
        Composition c = piece();
        c.tracks[0].locked = true;
        QVERIFY(doc->loadSong(c, "load").ok());
        QCoreApplication::processEvents();
        const StableId locked = doc->comp().tracks[0].id, other = doc->comp().tracks[1].id;
        const std::string start = toJson(doc->comp()).dump();
        QString err;
        QVERIFY(!m->setMidiVolume(locked, 10, &err));
        QVERIFY2(err.contains("locked"), qPrintable(err));
        QVERIFY(!m->setMidiPan(locked, 10, &err));
        QVERIFY2(err.contains("locked"), qPrintable(err));
        QCOMPARE(toJson(doc->comp()).dump(), start);
        const auto stored = [&] { return !doc->dirty() || !folder; };
        QVERIFY2(m->setMute(locked, true, &err), qPrintable(err));
        QVERIFY2(m->setSolo(locked, true, &err), qPrintable(err));
        QTRY_VERIFY_WITH_TIMEOUT(stored(), 10000);
        QVERIFY(doc->comp().tracks[0].muted && doc->comp().tracks[0].solo);
        // Solo only another track: takes the solo of the locked track away.
        QVERIFY2(m->setExclusiveSolo(other, &err), qPrintable(err));
        QTRY_VERIFY_WITH_TIMEOUT(stored(), 10000);
        QVERIFY(!doc->comp().tracks[0].solo && doc->comp().tracks[1].solo);
        for (int i = 0; i < 3; ++i) doc->undo();
        QCOMPARE(toJson(doc->comp()).dump(), start);
        for (int i = 0; i < 3; ++i) doc->redo();
        QVERIFY(doc->comp().tracks[0].muted && !doc->comp().tracks[0].solo);
        QCoreApplication::processEvents();
        QCOMPARE(m->table()->rowCount(), 3);
    }

    // MG-1659 (CAP-0237 AC-2): exclusive solo leaves only the chosen track soloed and audible, the State column says
    // why the others are silent, and one Undo restores the earlier solo set.
    void exclusiveSoloOneUndo() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        auto* m = w.trackMixer();
        auto* doc = w.document();
        const auto ids = std::vector<StableId>{doc->comp().tracks[0].id, doc->comp().tracks[1].id, doc->comp().tracks[2].id};
        QVERIFY(m->setSolo(ids[0], true));
        QVERIFY(m->setSolo(ids[1], true));
        QVERIFY(m->setMute(ids[0], true));
        QCoreApplication::processEvents();
        const int base = undoDepth(doc);
        auto* button = m->findChild<QPushButton*>("mixerExclusiveSolo");
        QVERIFY(button && !button->accessibleName().isEmpty());
        m->table()->setCurrentCell(2, TrackMixerPanel::Name);  // track C, from the keyboard
        QCoreApplication::processEvents();
        QVERIFY(button->isEnabled());
        button->click();
        QCoreApplication::processEvents();
        const auto& c = doc->comp();
        QVERIFY(!c.tracks[0].solo);
        QVERIFY(!c.tracks[1].solo);
        QVERIFY(c.tracks[2].solo);
        QVERIFY(c.tracks[0].muted);  // mute untouched
        QCOMPARE(undoDepth(doc), base + 1);
        QCOMPARE(m->stateText(ids[2]), QString("Audible"));
        QCOMPARE(m->stateText(ids[1]), QString("Silent: another track is soloed"));
        QCOMPARE(m->stateText(ids[0]), QString("Silent: muted"));
        QCOMPARE(m->table()->item(1, TrackMixerPanel::State)->text(), QString("Silent: another track is soloed"));
        QVERIFY(m->statusText().contains("one undo step"));
        // Already the only soloed track: nothing changes, no undo step, the status says so.
        QString err;
        QVERIFY(!m->setExclusiveSolo(ids[2], &err));
        QVERIFY(err.contains("already the only soloed track"));
        QCOMPARE(undoDepth(doc), base + 1);
        // One Undo restores the earlier solo set exactly.
        doc->undo();
        QCoreApplication::processEvents();
        QVERIFY(doc->comp().tracks[0].solo);
        QVERIFY(doc->comp().tracks[1].solo);
        QVERIFY(!doc->comp().tracks[2].solo);
        // The row context menu runs the same command on the current row.
        m->table()->setCurrentCell(1, TrackMixerPanel::Name);
        auto* action = m->table()->findChild<QAction*>("mixerExclusiveSoloAction");
        QVERIFY(action && m->table()->actions().contains(action));
        action->trigger();
        QCoreApplication::processEvents();
        QVERIFY(!doc->comp().tracks[0].solo);
        QVERIFY(doc->comp().tracks[1].solo);
        QVERIFY(!doc->comp().tracks[2].solo);
        // A track that no longer exists is refused and nothing changes.
        QVERIFY(!m->setExclusiveSolo(StableId(999999), &err));
        QVERIFY(err.contains("no longer exists"));
    }
    void previewValuesNeverTouchTheSong() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        auto* m = w.trackMixer();
        auto* doc = w.document();
        const StableId a = doc->comp().tracks[0].id;
        const Composition before = doc->comp();
        const int base = undoDepth(doc);
        QSignalSpy changed(m, &TrackMixerPanel::previewMixChanged);
        m->setPreviewTrim(a, -12.0);
        m->setPreviewMute(doc->comp().tracks[1].id, true);
        QCOMPARE(changed.count(), 2);
        QCOMPARE(undoDepth(doc), base);                       // no undo step
        QCOMPARE(toJson(doc->comp()).dump(), toJson(before).dump());  // the song is unchanged
        QVERIFY(!doc->dirty() || toJson(doc->comp()).dump() == toJson(before).dump());
        QCOMPARE(m->stateText(doc->comp().tracks[1].id), QString("Silent: preview mute"));
        m->resetPreview();
        QVERIFY(m->previewMix().neutral());
    }

    void transportRendersThePreviewMix() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        auto* m = w.trackMixer();
        auto* t = w.transport();
        auto* play = w.findChild<QAction*>("actionPlay");
        play->trigger();
        QVERIFY(t->isPlaying());
        const std::string neutralKey = t->snapshot().contentKey;
        const int renders = t->renderCount();
        m->setPreviewTrim(w.document()->comp().tracks[0].id, -6.0);  // invalidates the song
        QVERIFY(!t->isPlaying());
        QVERIFY(t->snapshot().stale);
        play->trigger();
        QVERIFY(t->isPlaying());
        QCOMPARE(t->renderCount(), renders + 1);
        QVERIFY(t->snapshot().contentKey != neutralKey);  // the mix is part of what is loaded
        w.findChild<QAction*>("actionStop")->trigger();
        for (const auto& tr : w.document()->comp().tracks) m->setPreviewMute(tr.id, true);
        play->trigger();  // everything preview-muted: nothing to preview, refused with a message
        QVERIFY(!t->isPlaying());
        QVERIFY(w.statusBar()->currentMessage().contains("Nothing to preview"));
    }

    void metersShowObservedLevelsInLogicalMode() {  // MG-517 (logical playback: no audio device in this test)
        QTemporaryDir d;
        MainWindow w(opts(d));
        Composition c = piece();
        c.tracks[1].muted = true;
        w.document()->setComposition(c, "test");
        QCoreApplication::processEvents();
        auto* m = w.trackMixer();
        for (const char* n : {"mixerMeterMode", "mixerMasterMeter", "mixerMeterReset"}) {
            auto* wdg = m->findChild<QWidget*>(n);  // MG-529: labels speak their text and keep the caption as description
            QVERIFY2(wdg && !(wdg->accessibleName().isEmpty() && wdg->accessibleDescription().isEmpty()), n);
        }
        QVERIFY(m->meterModeText().contains("No song audio loaded"));
        const StableId a = w.document()->comp().tracks[0].id, b = w.document()->comp().tracks[1].id;
        QCOMPARE(m->meterText(a), QString("No song audio loaded"));
        const int undo = undoDepth(w.document());
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(w.transport()->isPlaying());
        QVERIFY(w.measureMeters().ok());
        w.transport()->seek(0.1);
        m->refreshMeters();
        QVERIFY2(m->meterModeText().contains("logical playhead"), qPrintable(m->meterModeText()));
        QVERIFY(m->meterModeText().contains("not from device output"));
        QVERIFY2(m->meterText(a).contains("dBFS peak"), qPrintable(m->meterText(a)));
        QCOMPARE(m->meterText(b), QString("Inactive: muted"));
        QVERIFY(m->masterMeterText().contains("dBFS peak"));
        // Stopped: nothing is sounding, so no level is shown.
        w.findChild<QAction*>("actionStop")->trigger();
        m->refreshMeters();
        QCOMPARE(m->meterText(a), QString("silent"));
        QCOMPARE(undoDepth(w.document()), undo);  // FR-010: measuring is not an edit (undo/redo here invalidates the audio)
        // An edit makes the audio stale: meters clear instead of showing the old levels.
        QVERIFY(m->setMute(b, false));
        QCoreApplication::processEvents();
        m->refreshMeters();
        QCOMPARE(m->meterText(a), QString("No song audio loaded"));
        QCOMPARE(m->meterText(b), QString("No song audio loaded"));
        m->findChild<QPushButton*>("mixerMeterReset")->click();  // harmless without audio
        QCOMPARE(m->meterText(a), QString("No song audio loaded"));
    }

    void clipLatchesAndResetClears() {  // MG-517 T021: a dense loud chord drives its stem past full scale
        QTemporaryDir d;
        MainWindow w(opts(d));
        Composition c;
        c.timeMap.setTempo(0, 120);
        Track t;
        t.id = c.allocateId();
        t.name = "Loud";
        for (int p = 0; p < 40; ++p) t.notes.push_back({c.allocateId(), 960, 480, 36 + p, 127});  // at 1.0 s
        c.tracks.push_back(t);
        w.document()->setComposition(c, "test");
        QCoreApplication::processEvents();
        auto* m = w.trackMixer();
        const StableId id = w.document()->comp().tracks[0].id;
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(w.measureMeters().ok());
        QVERIFY(w.transport()->isPlaying());
        QVERIFY(w.meters()->timeline() && w.meters()->timeline()->tracks[0].clippedSamples > 0);
        w.transport()->seek(0.2);
        m->refreshMeters();
        QVERIFY2(!m->meterText(id).contains("CLIP"), qPrintable(m->meterText(id)));
        w.transport()->seek(1.9);  // the playhead passed the chord
        m->refreshMeters();
        QVERIFY2(m->meterText(id).contains(" CLIP"), qPrintable(m->meterText(id)));
        m->findChild<QPushButton*>("mixerMeterReset")->click();
        QVERIFY2(!m->meterText(id).contains("CLIP"), qPrintable(m->meterText(id)));
    }
};

MG_QTEST_MAIN(test_track_mixer, TestTrackMixer)
#include "test_track_mixer.moc"
