// MG-515 instrument browser core: the GM1 program list (16 families of 8), search by name, family and number, the
// one-note pitch audition that always ends in silence, and the set-track-instrument edit (locks, drum channel).
#include "mg_test_main.h"
#include <QtTest>
#include <cmath>

#include "midigenesis/export/audio.h"
#include "midigenesis/export/instrument_browser.h"
#include "midigenesis/export/production_midi.h"

using namespace mg;
using namespace mg::exporter;

class TestInstrumentBrowser : public QObject {
    Q_OBJECT
private slots:
    void programListAndFamilies() {
        const auto& all = gmPrograms();
        QCOMPARE(all.size(), std::size_t(128));
        for (int p = 0; p < 128; ++p) {
            QCOMPARE(all[std::size_t(p)].program, p);
            QCOMPARE(all[std::size_t(p)].name, gmProgramName(p));
            QCOMPARE(all[std::size_t(p)].family, p / 8);
        }
        QCOMPARE(QString(gmFamilyName(0)), QString("Piano"));
        QCOMPARE(QString(gmFamilyName(15)), QString("Sound effects"));
        QCOMPARE(QString(gmFamilyName(16)), QString("unknown"));
    }

    void search() {
        QCOMPARE(searchGmPrograms("").size(), std::size_t(128));
        QCOMPARE(searchGmPrograms("piano").size(), std::size_t(8));       // the Piano family (Harpsichord and Clavi by family)
        QCOMPARE(searchGmPrograms("  PIANO ").size(), std::size_t(8));    // case and spaces ignored
        const auto ens = searchGmPrograms("string ens");                   // every word must match
        QCOMPARE(ens.size(), std::size_t(4));
        QCOMPARE(QString::fromStdString(ens[0].name), QString("String Ensemble 1"));
        QCOMPARE(searchGmPrograms("1").size(), std::size_t(1));
        QCOMPARE(searchGmPrograms("1")[0].program, 0);                      // 1-based numbers
        QCOMPARE(QString::fromStdString(searchGmPrograms("128")[0].name), QString("Gunshot"));
        QVERIFY(searchGmPrograms("0").empty());
        QVERIFY(searchGmPrograms("129").empty());
        QCOMPARE(searchGmPrograms("", 4).size(), std::size_t(8));          // Bass family
        QCOMPARE(searchGmPrograms("sax", 8).size(), std::size_t(4));
        QVERIFY(searchGmPrograms("sax", 0).empty());
        QVERIFY(searchGmPrograms("theremin").empty());
    }

    void pitchPreviewEndsInSilence() {  // "no stuck preview notes": the audition is a finite offline render
        for (int pitch : {0, 21, 60, 108, 127}) {
            PitchPreviewRequest r;
            r.program = 40;
            r.pitch = pitch;
            auto c = makePitchPreview(r);
            QVERIFY(c.ok());
            QCOMPARE(c.value().tracks.size(), std::size_t(1));
            QCOMPARE(c.value().tracks[0].notes.size(), std::size_t(1));
            QCOMPARE(c.value().tracks[0].program, 40);
            audio::RenderOptions o;
            auto b = audio::render(c.value(), o);
            QVERIFY(b.ok());
            const std::size_t frames = b.value().frames();
            const std::size_t tail = std::size_t(0.2 * o.sampleRate);
            double peakTail = 0, peakAll = 0;
            for (std::size_t i = 0; i < frames; ++i) {
                const double v = std::abs(double(b.value().samples[i * 2]));
                peakAll = std::max(peakAll, v);
                if (i >= frames - tail) peakTail = std::max(peakTail, v);
            }
            QVERIFY2(peakAll > 0.001, qPrintable(QString("pitch %1 silent").arg(pitch)));
            QVERIFY2(peakTail < 1e-6, qPrintable(QString("pitch %1 still sounding at the end").arg(pitch)));
        }
        PitchPreviewRequest drum;
        drum.channel = 9;
        drum.pitch = 38;
        auto d = makePitchPreview(drum);
        QVERIFY(d.ok());
        QCOMPARE(d.value().tracks[0].role, TrackRole::Drums);
    }

    void pitchPreviewRefusals() {
        PitchPreviewRequest r;
        r.pitch = 128;
        QCOMPARE(QString::fromStdString(makePitchPreview(r).error().code), QString("preview.bad_pitch"));
        r.pitch = 60;
        r.program = -1;
        QCOMPARE(QString::fromStdString(makePitchPreview(r).error().code), QString("preview.bad_program"));
        r.program = 0;
        r.channel = 16;
        QCOMPARE(QString::fromStdString(makePitchPreview(r).error().code), QString("preview.bad_channel"));
        r.channel = 0;
        r.lengthTicks = 0;
        QCOMPARE(QString::fromStdString(makePitchPreview(r).error().code), QString("preview.bad_length"));
    }

    void setTrackInstrumentRules() {
        Composition c;
        Track melodic; melodic.id = c.allocateId(); melodic.channel = 0; melodic.program = 0;
        Track drums; drums.id = c.allocateId(); drums.channel = 9; drums.role = TrackRole::Drums;
        Track locked; locked.id = c.allocateId(); locked.channel = 1; locked.locked = true; locked.program = 5;
        c.tracks = {melodic, drums, locked};
        QVERIFY(setTrackInstrument(c, melodic.id, 40).ok());
        QCOMPARE(c.tracks[0].program, 40);
        QCOMPARE(QString::fromStdString(setTrackInstrument(c, drums.id, 40).error().code), QString("instrument.drum_track"));
        QCOMPARE(QString::fromStdString(setTrackInstrument(c, locked.id, 40).error().code), QString("instrument.locked"));
        QCOMPARE(c.tracks[2].program, 5);
        QCOMPARE(QString::fromStdString(setTrackInstrument(c, melodic.id, 128).error().code), QString("instrument.bad_program"));
        QCOMPARE(QString::fromStdString(setTrackInstrument(c, 999, 1).error().code), QString("instrument.no_track"));
    }
};

MG_QTEST_APPLESS_MAIN(test_instrument_browser, TestInstrumentBrowser)
#include "test_instrument_browser.moc"
