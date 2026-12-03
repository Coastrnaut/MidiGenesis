// MG-516 track mixer core: the mute/solo truth table, solo render identity, tick-0 CC7/CC10 song values that reach the
// exported MIDI, and preview-only values that never reach the song, the project JSON or an export.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/core/json.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/mixer.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::exporter;

namespace {
Composition three() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    for (int i = 0; i < 3; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = "T" + std::to_string(i);
        t.channel = i;
        t.program = i * 8;
        for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + i * 4 + n, 90});
        c.tracks.push_back(t);
    }
    return c;
}
}  // namespace

class TestMixer : public QObject {
    Q_OBJECT
private slots:
    void soloMuteTruthTable() {  // SC-001: all 64 mute/solo combinations of 3 tracks
        for (int bits = 0; bits < 64; ++bits) {
            Composition c = three();
            bool anySolo = false;
            for (int i = 0; i < 3; ++i) {
                c.tracks[std::size_t(i)].muted = (bits >> i) & 1;
                c.tracks[std::size_t(i)].solo = (bits >> (i + 3)) & 1;
                anySolo = anySolo || c.tracks[std::size_t(i)].solo;
            }
            for (int i = 0; i < 3; ++i) {
                const Track& t = c.tracks[std::size_t(i)];
                const bool expected = !t.muted && (!anySolo || t.solo);
                const Audibility a = audibility(c, t.id);
                QVERIFY2((a == Audibility::Audible) == expected, qPrintable(QString("bits %1 track %2 -> %3").arg(bits).arg(i).arg(audibilityName(a))));
                if (t.muted) QCOMPARE(a, Audibility::Muted);  // mute wins over solo
                else if (anySolo && !t.solo) QCOMPARE(a, Audibility::SoloedElsewhere);
            }
        }
    }

    void soloRenderEqualsMuteRender() {
        Composition solo = three();
        solo.tracks[1].solo = true;
        Composition mute = three();
        mute.tracks[0].muted = true;
        mute.tracks[2].muted = true;
        auto a = audio::render(solo);
        auto b = audio::render(mute);
        QVERIFY(a.ok() && b.ok());
        QVERIFY(a.value().samples == b.value().samples);  // sample-identical
        double peak = 0;
        for (float s : a.value().samples) peak = std::max(peak, double(std::abs(s)));
        QVERIFY(peak > 0.001);
    }

    void previewMuteAndStates() {
        Composition c = three();
        c.tracks[2].notes.clear();
        PreviewMix mix;
        mix.strips[c.tracks[0].id].previewMute = true;
        QCOMPARE(audibility(c, c.tracks[0].id, mix), Audibility::PreviewMuted);
        QCOMPARE(audibility(c, c.tracks[1].id, mix), Audibility::Audible);
        QCOMPARE(audibility(c, c.tracks[2].id, mix), Audibility::Empty);
        QCOMPARE(audibility(c, 9999, mix), Audibility::Empty);
        QCOMPARE(QString(audibilityName(Audibility::SoloedElsewhere)), QString("soloed_elsewhere"));
    }

    void midiVolumeAndPanAreSongValues() {
        Composition c = three();
        const StableId id = c.tracks[0].id;
        QCOMPARE(midiVolumeOf(c.tracks[0]), -1);
        QVERIFY(setMidiVolume(c, id, 100).ok());
        QVERIFY(setMidiPan(c, id, 32).ok());
        QCOMPARE(midiVolumeOf(c.tracks[0]), 100);
        QCOMPARE(midiPanOf(c.tracks[0]), 32);
        QVERIFY(setMidiVolume(c, id, 90).ok());  // replaced, never duplicated
        QCOMPARE(std::count_if(c.tracks[0].controls.begin(), c.tracks[0].controls.end(),
                               [](const ControlEvent& e) { return e.type == ControlType::ControlChange && e.a == kCcVolume; }), 1);
        QCOMPARE(midiVolumeOf(c.tracks[0]), 90);
        QCOMPARE(QString::fromStdString(setMidiVolume(c, id, 128).error().code), QString("mixer.bad_value"));
        QCOMPARE(QString::fromStdString(setMidiVolume(c, 9999, 1).error().code), QString("mixer.no_track"));
        c.tracks[1].locked = true;
        QCOMPARE(QString::fromStdString(setMidiPan(c, c.tracks[1].id, 1).error().code), QString("mixer.locked"));
        QVERIFY(setTrackMute(c, c.tracks[1].id, true).ok());  // monitoring flags stay available on locked tracks
        QVERIFY(setTrackSolo(c, c.tracks[1].id, true).ok());
        // Exported MIDI carries the controllers; muted tracks are kept by the standard export.
        midi::ImportReport rep;
        auto back = midi::smfToComposition(midi::compositionToSmf(c), rep);
        QVERIFY(back.ok());
        QCOMPARE(back.value().tracks.size(), c.tracks.size());
        bool cc7 = false, cc10 = false;
        for (const auto& t : back.value().tracks)
            for (const auto& e : t.controls) {
                cc7 = cc7 || (e.type == ControlType::ControlChange && e.a == 7 && e.b == 90);
                cc10 = cc10 || (e.type == ControlType::ControlChange && e.a == 10 && e.b == 32);
            }
        QVERIFY(cc7 && cc10);
        QVERIFY(setMidiVolume(c, id, -1).ok());  // "not set" removes it
        QCOMPARE(midiVolumeOf(c.tracks[0]), -1);
    }

    void previewMixNeverReachesSongOrExport() {  // SC-002
        Composition c = three();
        const std::string jsonBefore = toJson(c).dump();
        const auto smfBefore = midi::writeSmf(midi::compositionToSmf(c));
        PreviewMix mix;
        QVERIFY(mix.neutral());
        QVERIFY(mix.key().empty());
        mix.strips[c.tracks[0].id].trimDb = -12.0;
        mix.strips[c.tracks[1].id].previewMute = true;
        QVERIFY(!mix.neutral());
        const std::string key = mix.key();
        QVERIFY(!key.empty());
        QCOMPARE(mix.key(), key);  // stable
        Composition preview = applyPreviewMix(c, mix);
        QCOMPARE(toJson(c).dump(), jsonBefore);                                   // the input is unchanged
        QVERIFY(midi::writeSmf(midi::compositionToSmf(c)) == smfBefore);          // the export is unchanged
        QVERIFY(preview.tracks[1].muted);
        QCOMPARE(preview.tracks[0].notes[0].velocity, int(std::lround(90 * std::pow(10.0, -12.0 / 20.0))));
        QVERIFY(toJson(c).dump().find("trim") == std::string::npos);
        PreviewMix loud;
        loud.strips[c.tracks[2].id].trimDb = 50.0;  // clamped to +12 dB and to velocity 127
        Composition l = applyPreviewMix(c, loud);
        for (const auto& n : l.tracks[2].notes) QVERIFY(n.velocity >= 1 && n.velocity <= 127);
    }
};

MG_QTEST_APPLESS_MAIN(test_mixer, TestMixer)
#include "test_mixer.moc"
