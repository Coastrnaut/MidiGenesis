// MG-1658 (CAP-0237 AC-1): audio level per bar (RMS in dBFS) of the offline FluidSynth render, with SoundFont and render
// settings shown, captioned "audio level of this render, not listener energy" and drawn beside the Energy curve panel's
// MIDI proxies. A stand-in SoundFont backend renders a known constant amplitude per bar (no FluidSynth needed).
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

#include "audio_level_view.h"
#include "document.h"
#include "energy_curve_panel.h"
#include "mainwindow.h"
#include "midigenesis/export/audio_level.h"

using namespace mg;
using namespace mg::gui;

namespace {
const std::vector<double> kAmps{0.5, 0.25, 0.0, 0.1};

Composition fixture() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    c.timeMap.setTempo(c.timeMap.barToTick(2), 90);  // bars 3-4 are longer
    c.sections = {Section{"A", "verse", 0, 4, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int b = 0; b < 4; ++b) t.notes.push_back({c.allocateId(), c.timeMap.barToTick(b), 960, 60, 90});
    c.tracks = {t};
    return c;
}

// Plays an approved stand-in SoundFont: a constant per-bar amplitude (RMS = amplitude) on both channels.
class StandInBackend : public exporter::SynthBackend {
public:
    mutable int renders = 0;
    bool fail = false;
    std::string name() const override { return "fluidsynth-standin"; }
    bool available(std::string* = nullptr) const override { return true; }
    std::optional<exporter::SoundFontUse> soundFont() const override {
        return exporter::SoundFontUse{"Test GM", "0123456789abcdef0123456789abcdef", "CC0"};
    }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const override {
        ++renders;
        if (fail) return Result<audio::Buffer>::fail("render.failed", "the synthesizer stopped");
        audio::Buffer b;
        b.sampleRate = opt.sampleRate;
        b.channels = 2;
        const double end = c.timeMap.tickToSeconds(c.timeMap.barToTick(4)) + opt.tailSeconds;
        const auto frames = static_cast<std::size_t>(end * b.sampleRate);
        b.samples.assign(frames * 2, 0.0f);
        for (int bar = 0; bar < 4; ++bar) {
            const auto f0 = static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(c.timeMap.barToTick(bar)) * b.sampleRate));
            const auto f1 = static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(c.timeMap.barToTick(bar + 1)) * b.sampleRate));
            for (std::size_t f = f0; f < f1 && f < frames; ++f) {
                const float v = float((f % 2) ? kAmps[std::size_t(bar)] : -kAmps[std::size_t(bar)]);
                b.samples[2 * f] = v;
                b.samples[2 * f + 1] = v;
            }
        }
        return b;
    }
};

class OscillatorOnly : public exporter::OscillatorBackend {
public:
    mutable int renders = 0;
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& o) const override {
        ++renders;
        return exporter::OscillatorBackend::render(c, o);
    }
};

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
}  // namespace

class TestAudioLevel : public QObject {
    Q_OBJECT
private slots:
    void levelsPerBar() {
        StandInBackend backend;
        auto m = exporter::measureAudioLevel(fixture(), backend);
        QVERIFY2(m.ok(), m.ok() ? "" : m.error().message.c_str());
        QCOMPARE(m->bars.size(), std::size_t(4));
        for (int b = 0; b < 4; ++b) {
            const auto& l = m->bars[std::size_t(b)];
            QCOMPARE(l.bar, b);
            if (kAmps[std::size_t(b)] == 0.0) {
                QVERIFY(l.silent);
                QCOMPARE(l.dbfs, exporter::kAudioLevelFloorDbfs);
            } else {
                QVERIFY(!l.silent);
                QVERIFY2(std::abs(l.dbfs - 20.0 * std::log10(kAmps[std::size_t(b)])) < 0.05, qPrintable(QString::number(l.dbfs)));
            }
        }
        QCOMPARE(m->settingsText(), std::string("Render: fluidsynth-standin; SoundFont Test GM (0123456789ab); 44100 Hz; master gain 0.25; "
                                                "limiter on; tail 1.0 s; all tracks"));
        QVERIFY(!m->options.respectMute);
        QCOMPARE(std::string(exporter::kAudioLevelCaption), std::string("audio level of this render, not listener energy"));
    }

    void viewBesideEnergyCurve() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->loadSong(fixture(), QStringLiteral("fixture"));
        auto* dock = w.findChild<QDockWidget*>(QStringLiteral("dockEnergyCurve"));
        QVERIFY(dock);
        auto* scroll = qobject_cast<QScrollArea*>(dock->widget());
        QVERIFY(scroll);
        auto* split = qobject_cast<QSplitter*>(scroll->widget());
        QVERIFY(split);
        QCOMPARE(split->count(), 2);
        QVERIFY(qobject_cast<EnergyCurvePanel*>(split->widget(0)));  // the MIDI proxies stay, first
        auto* view = qobject_cast<AudioLevelView*>(split->widget(1));
        QVERIFY(view);
        QCOMPARE(view->findChild<QLabel*>(QStringLiteral("audioLevelCaption"))->text(),
                 QStringLiteral("audio level of this render, not listener energy"));
        auto backend = std::make_shared<StandInBackend>();
        view->setBackendProvider([backend] { return backend; });
        QCOMPARE(backend->renders, 0);  // nothing rendered before the command
        view->findChild<QPushButton*>(QStringLiteral("audioLevelMeasure"))->click();
        QCOMPARE(backend->renders, 1);
        auto* list = view->findChild<QListWidget*>(QStringLiteral("audioLevelList"));
        QCOMPARE(list->count(), 4);
        QCOMPARE(list->item(0)->text(), QStringLiteral("bar 1: -6.0 dBFS"));
        QCOMPARE(list->item(2)->text(), QStringLiteral("bar 3: silent"));
        QVERIFY(view->settingsText().contains(QStringLiteral("SoundFont Test GM (0123456789ab)")));
        // A song edit marks the result out of date and never renders by itself.
        QVERIFY(w.document()->apply(QStringLiteral("edit"), [](Composition& c) {
            c.tracks[0].notes[0].velocity = 50;
            return okStatus();
        }));
        QVERIFY(view->outOfDate());
        QCOMPARE(view->statusText(), QStringLiteral("Out of date: the song changed since this render; measure again."));
        QCOMPARE(backend->renders, 1);
    }

    void refusesWithoutSoundFont() {
        const Composition song = fixture();
        OscillatorOnly osc;
        auto r = exporter::measureAudioLevel(song, osc);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("audio_level.no_soundfont"));
        QVERIFY(r.error().message.rfind("Audio level needs the FluidSynth render with an approved SoundFont: ", 0) == 0);
        QCOMPARE(osc.renders, 0);
        StandInBackend broken;
        broken.fail = true;
        auto f = exporter::measureAudioLevel(song, broken);
        QVERIFY(!f.ok());
        QCOMPARE(f.error().code, std::string("audio_level.render_failed"));
        QCOMPARE(f.error().message, std::string("Audio level not measured: the synthesizer stopped"));
        // The view: no measurement is kept after a refusal.
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->loadSong(song, QStringLiteral("fixture"));
        auto* view = w.findChild<AudioLevelView*>(QStringLiteral("audioLevelView"));
        QVERIFY(view);
        auto oscPtr = std::make_shared<OscillatorOnly>();
        view->setBackendProvider([oscPtr] { return oscPtr; });
        QVERIFY(!view->measure());
        QVERIFY(!view->measurement());
        QCOMPARE(oscPtr->renders, 0);
        QVERIFY(view->statusText().startsWith(QStringLiteral("Audio level needs the FluidSynth render with an approved SoundFont")));
    }
};

MG_QTEST_MAIN(test_audio_level, TestAudioLevel)
#include "test_audio_level.moc"
