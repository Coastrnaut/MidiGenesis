// MG-2300 (extends MG-062, backlog.r8_027.ac01): the studio window's Play status names the active sound source and,
// when a configured FluidSynth cannot be used, the fallback cause. Offscreen, offline: the FluidSynth library path is a
// file that does not exist inside a temporary folder, so nothing is loaded and no SoundFont is read.
//   fallbackNamesCause: library missing, source FluidSynth, Transport > Play; the status names the oscillator, says
//     FluidSynth cannot be used and gives the same cause as the Instrument preview. Planted: the status of the passed
//     MG-062 state (the renderer name only) fed to the same check must fail.
//   noFalseWarning: default settings (nothing configured), Play; the status names the oscillator with no fallback text.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QLineEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "instrument_preview.h"
#include "mainwindow.h"
#include "midigenesis/qt/transport.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options options(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
Composition lead() {
    Composition c;
    c.title = "MG-2300";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, 60 + (i % 5), 90});
    c.tracks.push_back(t);
    return c;
}
QAction* action(MainWindow& w, const char* name) { return w.findChild<QAction*>(name); }

// Empty when the status names the oscillator, says FluidSynth cannot be used and carries the cause.
QString checkFallbackStatus(const QString& status, const QString& cause) {
    if (!status.contains("original oscillator synth")) return "status does not name the oscillator synth: " + status;
    if (!status.contains("FluidSynth cannot be used")) return "status does not say FluidSynth cannot be used: " + status;
    if (cause.isEmpty() || !status.contains(cause)) return "status does not give the fallback cause '" + cause + "': " + status;
    return {};
}
}  // namespace

class TestMg2300PlayFallbackReason : public QObject {
    Q_OBJECT
private slots:
    void fallbackNamesCause() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        MainWindow w(options(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.document()->setComposition(lead(), "seed");
        InstrumentPreviewPanel* p = w.instrumentPreview();
        QVERIFY(p);
        auto* source = p->findChild<QComboBox*>("instrumentSource");
        auto* lib = p->findChild<QLineEdit*>("fluidLibraryPath");
        auto* sf = p->findChild<QLineEdit*>("soundFontPath");
        QVERIFY(source && lib && sf);
        lib->setText(d.filePath("missing/libfluidsynth-3.dll"));
        sf->setText(d.filePath("missing/gm.sf2"));
        (void)p->applyBackendSettings();
        source->setCurrentIndex(source->findData("fluidsynth"));
        settle();
        QVERIFY2(!p->resolution().usingFluidSynth, "FluidSynth reported in use although it is missing");
        QVERIFY2(p->resolution().fellBack, "the resolution did not fall back");
        const QString cause = p->resolution().cause;
        QVERIFY2(!cause.isEmpty(), "the resolution carries no cause");
        QAction* play = action(w, "actionPlay");
        QVERIFY(play);
        play->trigger();
        settle();
        const QString status = w.statusBar()->currentMessage();
        const QString shipped = checkFallbackStatus(status, cause);
        QVERIFY2(shipped.isEmpty(), qPrintable(shipped));
        // Planted: MG-062's passed state named the renderer only.
        const QString planted = checkFallbackStatus(w.transport()->describe() + " (original oscillator synth)", cause);
        qInfo("planted renderer-name-only status: %s", qPrintable(planted.isEmpty() ? QStringLiteral("NOT caught") : planted));
        QVERIFY2(!planted.isEmpty(), "planted renderer-name-only status was not caught");
        if (QAction* stop = action(w, "actionStop")) stop->trigger();
    }
    void noFalseWarning() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        MainWindow w(options(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.document()->setComposition(lead(), "seed");
        QVERIFY(w.instrumentPreview());
        QVERIFY2(!w.instrumentPreview()->resolution().fellBack, "nothing configured, yet a fallback is reported");
        QAction* play = action(w, "actionPlay");
        QVERIFY(play);
        play->trigger();
        settle();
        const QString status = w.statusBar()->currentMessage();
        QVERIFY2(status.contains("original oscillator synth"), qPrintable("status does not name the oscillator: " + status));
        QVERIFY2(!status.contains("cannot be used"), qPrintable("false fallback warning: " + status));
        if (QAction* stop = action(w, "actionStop")) stop->trigger();
    }
};

MG_QTEST_MAIN(mg2300_play_fallback_reason, TestMg2300PlayFallbackReason)
#include "mg2300_play_fallback_reason_test.moc"
