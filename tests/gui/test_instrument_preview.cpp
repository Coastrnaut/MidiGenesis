// MG-294 studio instrument preview (offscreen, no audio device, no FluidSynth): the dock exists with accessible names
// on every control, a preview renders the selected track with the same instrument identity as the full render,
// drum tracks stay on the drum channel, applying a program is one undo step and respects locks, and the backend
// settings switch to the substitute library only after an explicit approval (oscillator with a reason otherwise).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QAudioDevice>
#include <QStatusBar>
#include <QtTest>

#include "instrument_preview.h"
#include "mainwindow.h"
#include "midigenesis/export/fluidsynth.h"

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
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2,verse:2";
    r.seed = 31;
    return gen::composeSong(r).value();
}
QString writeSf(const QTemporaryDir& d) {
    QByteArray b("RIFF");
    quint32 n = 4 + 7;
    b.append(reinterpret_cast<const char*>(&n), 4);
    b.append("sfbkpayload");
    QFile f(d.filePath("gm.sf2"));
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write(b);
    f.close();
    return d.filePath("gm.sf2");
}
}  // namespace

class TestInstrumentPreview : public QObject {
    Q_OBJECT
private slots:
    void dockAndAccessibleNames() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* dock = w.findChild<QDockWidget*>("instrumentPreviewDock");
        QVERIFY(dock);
        QVERIFY(!dock->accessibleName().isEmpty());
        auto* p = w.instrumentPreview();
        QVERIFY(p);
        const QStringList names = {"previewTrack", "previewProgram", "previewMode", "previewPlay", "previewStop",
                                   "previewApplyProgram", "fluidLibraryPath", "fluidLibraryBrowse", "soundFontPath",
                                   "soundFontBrowse", "soundFontLicense", "soundFontApprover", "soundFontApprove",
                                   "backendApply", "backendStatus", "soundDeviceCheck", "soundDeviceReport"};  // the last two: MG-5336
        for (const auto& n : names) {
            auto* wdg = p->findChild<QWidget*>(n);
            QVERIFY2(wdg, qPrintable(n));
            QVERIFY2((!wdg->accessibleName().isEmpty() || !wdg->accessibleDescription().isEmpty()), qPrintable(n));  // MG-529 label policy
        }
        int missing = 0;  // SC-005: every interactive control
        for (auto* b : p->findChildren<QAbstractButton*>()) missing += b->accessibleName().isEmpty();
        for (auto* c : p->findChildren<QComboBox*>()) missing += c->accessibleName().isEmpty();
        for (auto* e : p->findChildren<QLineEdit*>()) {
            if (qobject_cast<QComboBox*>(e->parentWidget())) continue;  // combo editors are named by the combo
            missing += e->accessibleName().isEmpty();
        }
        QCOMPARE(missing, 0);
        QCOMPARE(p->findChild<QComboBox*>("previewProgram")->count(), 128);
        dock->hide();
        auto* show = w.findChild<QAction*>("actionInstrumentPreview");  // View > Instrument preview
        QVERIFY(show);
        show->trigger();
        QVERIFY(!dock->isHidden());
    }

    void previewUsesTheTrackInstrument() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* p = w.instrumentPreview();
        QCOMPARE(p->resolution().code, QString("fluidsynth.not_configured"));
        QVERIFY(p->statusText().contains("oscillator", Qt::CaseInsensitive));
        w.document()->setComposition(piece(), "test");
        auto* trackBox = p->findChild<QComboBox*>("previewTrack");
        QCOMPARE(trackBox->count(), int(w.document()->comp().tracks.size()));
        for (int i = 0; i < trackBox->count(); ++i) {
            trackBox->setCurrentIndex(i);
            const Track& t = w.document()->comp().tracks[std::size_t(i)];
            QCOMPARE(p->findChild<QComboBox*>("previewProgram")->currentIndex(), t.program);
            QVERIFY(p->preview());
            QVERIFY(p->lastPreviewIdentity() == exporter::instrumentIdentity(*p->backend(), t));
            QVERIFY(w.player()->duration() > 0.5);
            if (t.channel == 9) QCOMPARE(p->lastPreviewIdentity().bank, 128);
        }
        p->stop();
        QVERIFY(!w.player()->isPlaying());
    }

    // MG-5336: the check of the sound device is offered, never starts by itself, and says why it wasn't done.
    void soundDeviceCheckSaysWhyItWasNotDone() {
        QTemporaryDir d;
        MainWindow w(opts(d));  // plays without an audio device
        auto* p = w.instrumentPreview();
        auto* check = p->findChild<QAbstractButton*>("soundDeviceCheck");
        auto* report = p->findChild<QLabel*>("soundDeviceReport");
        QVERIFY(check && report);
        QVERIFY(report->text().isEmpty());
        QVERIFY(check->focusPolicy() & Qt::TabFocus);
        w.document()->setComposition(piece(), "test");
        const std::string before = toJson(w.document()->comp()).dump();
        const bool undo = w.document()->canUndo();
        check->click();
        QCOMPARE(report->text(), QString("Sound device check: not done, because this window plays without an audio device."));
        QVERIFY(check->isEnabled());
        QVERIFY(p->preview());
        QVERIFY(w.transport()->isPlaying());
        check->click();
        QCOMPARE(report->text(), QString("Sound device check: not done, because something is playing. Stop it, then check again."));
        QVERIFY(w.transport()->isPlaying());  // left alone
        p->stop();
        QCOMPARE(toJson(w.document()->comp()).dump(), before);
        QCOMPARE(w.document()->canUndo(), undo);
    }

    // Planted: a computer without a sound device. The window would use one (audioDevice stays true); none is opened.
    void soundDeviceCheckReportsAMissingDevice() {
        QTemporaryDir d;
        auto o = opts(d);
        o.audioDevice = true;
        MainWindow w(o);
        int asked = 0;
        w.player()->setDeviceSource([&asked] { ++asked; return QAudioDevice(); });
        auto* p = w.instrumentPreview();
        QCOMPARE(asked, 0);
        p->findChild<QAbstractButton*>("soundDeviceCheck")->click();
        QCOMPARE(asked, 1);
        QCOMPARE(p->findChild<QLabel*>("soundDeviceReport")->text(),
                 QString("Sound device check: no audio output device was found. Connect or turn on an audio output, then check again."));
        QVERIFY(!p->findChild<QLabel*>("soundDeviceReport")->isHidden());
        QVERIFY(p->findChild<QAbstractButton*>("soundDeviceCheck")->isEnabled());
        QVERIFY(!w.transport()->isPlaying());
    }

    // Planted results: the words of each one. None of them says that the sound was heard.
    void soundDeviceReportWords() {
        qt::DeviceSmoke r;
        r.deviceFound = true;
        r.deviceName = "Desk speakers";
        r.started = true;
        QCOMPARE(soundDeviceReport(r), QString("Sound device check: Desk speakers took the sound. If you heard nothing, check its volume and whether it is the device you listen to."));
        r.started = false;
        QCOMPARE(soundDeviceReport(r), QString("Sound device check: Desk speakers was found, but it took no sound. Check that it is on and that no other program holds it."));
        r.error = "audio output could not start";
        QCOMPARE(soundDeviceReport(r), QString("Sound device check: Desk speakers was found, but it took no sound (audio output could not start). Check that it is on and that no other program holds it."));
    }

    // MG-5336: Play and Preview instrument without a device still give the reason.
    void playWithoutADeviceSaysSo() {
        QTemporaryDir d;
        auto o = opts(d);
        o.audioDevice = true;
        MainWindow w(o);
        w.player()->setDeviceSource([] { return QAudioDevice(); });
        w.document()->setComposition(piece(), "test");
        w.findChild<QAction*>("actionPlay")->trigger();
        QCOMPARE(w.statusBar()->currentMessage(), QString("no audio output device"));
        QVERIFY(!w.transport()->isPlaying());
        auto* p = w.instrumentPreview();
        p->findChild<QAbstractButton*>("previewPlay")->click();
        QCOMPARE(p->statusText(), QString("Preview rendered; playback unavailable: no audio output device"));
        QVERIFY(!w.transport()->isPlaying());
    }

    void applyProgramIsOneUndoStepAndRespectsLocks() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* p = w.instrumentPreview();
        auto c = piece();
        w.document()->setComposition(c, "test");
        auto* trackBox = p->findChild<QComboBox*>("previewTrack");
        trackBox->setCurrentIndex(0);
        const int before = w.document()->comp().tracks[0].program;
        const int next = (before + 5) % 128;
        p->findChild<QComboBox*>("previewProgram")->setCurrentIndex(next);
        QVERIFY(p->preview());
        QCOMPARE(p->lastPreviewIdentity().program, next);           // audition the override
        QCOMPARE(w.document()->comp().tracks[0].program, before);   // without changing the document
        QVERIFY(p->applyProgram());
        QCOMPARE(w.document()->comp().tracks[0].program, next);
        w.document()->undo();
        QCOMPARE(w.document()->comp().tracks[0].program, before);
        c.tracks[0].locked = true;
        w.document()->setComposition(c, "locked");
        trackBox->setCurrentIndex(0);
        p->findChild<QComboBox*>("previewProgram")->setCurrentIndex(next);
        QString err;
        QVERIFY(!p->applyProgram(&err));
        QVERIFY(err.contains("lock", Qt::CaseInsensitive));
        QCOMPARE(w.document()->comp().tracks[0].program, c.tracks[0].program);
    }

    void backendSettingsNeedApproval() {
        QTemporaryDir d;
        QString sf = writeSf(d);
        {
            MainWindow w(opts(d));
            auto* p = w.instrumentPreview();
            p->findChild<QLineEdit*>("fluidLibraryPath")->setText(MG_FAKE_FLUIDSYNTH);
            p->findChild<QLineEdit*>("soundFontPath")->setText(sf);
            QVERIFY(!p->applyBackendSettings());  // not approved yet: oscillator with reason
            QCOMPARE(p->resolution().code, QString("soundfont.unapproved"));
            QVERIFY(p->statusText().contains("not approved", Qt::CaseInsensitive));
            QString err;
            QVERIFY(!p->recordApproval(&err));  // license and approver required
            p->findChild<QLineEdit*>("soundFontLicense")->setText("MIT");
            p->findChild<QLineEdit*>("soundFontApprover")->setText("owner");
            QVERIFY(p->recordApproval(&err));
            QVERIFY(p->applyBackendSettings());
            QVERIFY(p->resolution().usingFluidSynth);
            QVERIFY(p->statusText().contains("FluidSynth 2.9.0-mgfake"));
            w.document()->setComposition(piece(), "test");
            p->findChild<QComboBox*>("previewTrack")->setCurrentIndex(0);
            QVERIFY(p->preview());
            QVERIFY(QString::fromStdString(p->lastPreviewIdentity().instrumentSet).startsWith("fluidsynth-2.9.0-mgfake/gm.sf2#"));
            QVERIFY(QFile::exists(d.filePath("soundfonts.json")));  // user-local manifest next to the settings file
        }
        MainWindow again(opts(d));  // persisted across sessions
        QVERIFY(again.instrumentPreview()->resolution().usingFluidSynth);
        QCOMPARE(again.instrumentPreview()->findChild<QLineEdit*>("soundFontPath")->text(), sf);
    }

    void sourceSelectorRightsAndVisibleFallback() {  // MG-514
        QTemporaryDir d;
        QString sf = writeSf(d);
        {
            MainWindow w(opts(d));
            auto* p = w.instrumentPreview();
            auto* source = p->findChild<QComboBox*>("instrumentSource");
            auto* banner = p->findChild<QLabel*>("instrumentFallback");
            auto* rights = p->findChild<QLabel*>("soundFontRights");
            auto* list = p->findChild<QListWidget*>("approvedSoundFonts");
            QVERIFY(source && banner && rights && list);
            for (QWidget* wdg : std::initializer_list<QWidget*>{source, banner, rights, list}) QVERIFY(!wdg->accessibleName().isEmpty() || !wdg->accessibleDescription().isEmpty());  // MG-529 label policy
            QCOMPARE(source->count(), 3);
            QCOMPARE(source->currentData().toString(), QString("automatic"));
            QVERIFY(banner->isHidden());  // nothing configured: neutral, no fallback warning
            QVERIFY(rights->text().contains("No SoundFont", Qt::CaseInsensitive));
            // Explicit FluidSynth with an unapproved SoundFont: visible fallback, preview still plays (oscillator).
            p->findChild<QLineEdit*>("fluidLibraryPath")->setText(MG_FAKE_FLUIDSYNTH);
            p->findChild<QLineEdit*>("soundFontPath")->setText(sf);
            QVERIFY(!p->applyBackendSettings());
            source->setCurrentIndex(source->findData("fluidsynth"));
            QVERIFY(!banner->isHidden());
            QVERIFY(banner->text().contains("cannot be used"));
            QVERIFY(banner->text().contains("not approved"));
            QVERIFY(rights->text().contains("not approved", Qt::CaseInsensitive));
            QCOMPARE(list->count(), 0);
            w.document()->setComposition(piece(), "test");
            p->findChild<QComboBox*>("previewTrack")->setCurrentIndex(0);
            QVERIFY(p->preview());
            QCOMPARE(QString::fromStdString(p->lastPreviewIdentity().instrumentSet), QString(audio::kInstrumentSetId));
            // Approve: FluidSynth is used, rights shown, list filled, banner hidden.
            p->findChild<QLineEdit*>("soundFontLicense")->setText("MIT");
            p->findChild<QLineEdit*>("soundFontApprover")->setText("owner");
            QVERIFY(p->recordApproval());
            QVERIFY(p->applyBackendSettings());
            QVERIFY(banner->isHidden());
            QVERIFY(rights->text().contains("license MIT"));
            QVERIFY(rights->text().contains("approved by owner"));
            QCOMPARE(list->count(), 1);
            // Choosing the oscillator: the next preview uses it and the shared transport was invalidated.
            QVERIFY(p->preview());
            QVERIFY(w.transport()->isPlaying());
            source->setCurrentIndex(source->findData("oscillator"));
            QVERIFY(!w.transport()->isPlaying());
            QVERIFY(w.transport()->snapshot().stale);
            QVERIFY(banner->isHidden());
            QVERIFY(!p->resolution().usingFluidSynth);
            QCOMPARE(p->resolution().code, QString("instrument.oscillator_selected"));
            QVERIFY(p->preview());
            QCOMPARE(QString::fromStdString(p->lastPreviewIdentity().instrumentSet), QString(audio::kInstrumentSetId));
        }
        MainWindow again(opts(d));  // the choice persists
        QCOMPARE(again.instrumentPreview()->findChild<QComboBox*>("instrumentSource")->currentData().toString(), QString("oscillator"));
        QVERIFY(!again.instrumentPreview()->resolution().usingFluidSynth);
    }
};

MG_QTEST_MAIN(test_instrument_preview, TestInstrumentPreview)
#include "test_instrument_preview.moc"
