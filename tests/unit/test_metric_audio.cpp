// MG-269 audio preview descriptors: analytic PCM fixtures with closed-form values, timbre vs composition
// separation on the project's own instrument set, and unknown / error paths. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/export/audio.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
const MetricValue* get(const std::vector<MetricValue>& v, const std::string& id) {
    for (auto& m : v) if (m.id == id) return &m;
    return nullptr;
}
double raw(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->raw : -1e9; }
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
bool near(double a, double b, double eps) { return std::abs(a - b) < eps; }
const char* kIds[] = {"audio.rms_dbfs", "audio.peak_dbfs", "audio.clipping_ratio", "audio.crest_factor_db",
                      "audio.silence_fraction", "audio.transient_density", "audio.spectral_centroid_hz"};
constexpr double kPi = 3.14159265358979323846;

// Mono or stereo clip from a function of time (seconds) in -1..1, quantized like the WAV export.
PcmClip clip(double seconds, int channels, const std::function<double(double)>& f, int rate = 22050) {
    PcmClip c;
    c.sampleRate = rate;
    c.channels = channels;
    auto frames = static_cast<std::size_t>(std::llround(seconds * rate));
    for (std::size_t i = 0; i < frames; ++i) {
        double x = std::clamp(f(double(i) / rate), -1.0, 1.0);
        auto s = static_cast<std::int16_t>(std::lround(x * 32767.0));
        for (int ch = 0; ch < channels; ++ch) c.samples.push_back(s);
    }
    return c;
}
double sine(double t) { return 0.5 * std::sin(2 * kPi * 1000.0 * t); }

Composition melody(int program, const std::vector<std::pair<Tick, Tick>>& notes) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    Track t = fxTrack(c, TrackRole::Lead, 0);
    t.program = program;
    int p = 60;
    for (auto [s, d] : notes) fxNote(c, t, s, d, p++ % 12 + 60, 100);
    c.tracks.push_back(t);
    return c;
}
std::vector<std::pair<Tick, Tick>> evenNotes(int count, Tick spacing, Tick dur) {
    std::vector<std::pair<Tick, Tick>> v;
    for (int i = 0; i < count; ++i) v.push_back({Tick(i) * spacing, dur});
    return v;
}
}  // namespace

class TestMetricAudio : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("audio"));
            QCOMPARE(int(s->kind), int(MetricKind::Descriptor));
            QVERIFY2(s->direction.find("better") == std::string::npos, id);
            QVERIFY2(s->scope.find("midigenesis-osc-v1") != std::string::npos, id);
        }
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "audio"; }), std::ptrdiff_t(7));
        QVERIFY(metricCount() >= kBaselineMetricCount + 71);  // 110 at MG-269
        auto c = melody(0, evenNotes(4, 480, 240));
        auto ext = computeExtendedMetrics(c);
        auto a = computeAudioPreviewDescriptors(c);
        QCOMPARE(a.size(), std::size_t(7));
        for (std::size_t i = 0; i < a.size(); ++i) {
            QCOMPARE(a[i].id, std::string(kIds[i]));
            QCOMPARE(get(ext, kIds[i])->raw, a[i].raw);
            QCOMPARE(get(ext, kIds[i])->unknown, a[i].unknown);
        }
        auto opt = audioPreviewOptions();
        QCOMPARE(opt.sampleRate, 22050);
        QCOMPARE(opt.tailSeconds, 1.0);
        QVERIFY(opt.limiter);
        QCOMPARE(opt.maxSeconds, 600.0);
    }
    // US1: 1 kHz sine, amplitude 0.5, 1 s: RMS -9.031 dBFS, peak -6.021, crest 3.010 dB, centroid ~1000 Hz.
    void analyticSine() {
        for (int ch : {1, 2}) {
            auto m = computeAudioDescriptors(clip(1.0, ch, sine));
            QVERIFY(near(raw(m, "audio.rms_dbfs"), 20 * std::log10(0.5 / std::sqrt(2.0)), 0.01));
            QVERIFY(near(raw(m, "audio.peak_dbfs"), 20 * std::log10(0.5), 0.01));
            QVERIFY(near(raw(m, "audio.crest_factor_db"), 10 * std::log10(2.0), 0.01));
            QCOMPARE(raw(m, "audio.silence_fraction"), 0.0);
            QCOMPARE(raw(m, "audio.clipping_ratio"), 0.0);
            QVERIFY2(near(raw(m, "audio.spectral_centroid_hz"), 1000.0, 20.0), std::to_string(raw(m, "audio.spectral_centroid_hz")).c_str());
            QCOMPARE(raw(m, "audio.transient_density"), 1.0);  // one onset (the start) in 1 s
            QVERIFY(near(get(m, "audio.rms_dbfs")->value, (raw(m, "audio.rms_dbfs") + 60) / 60, 1e-12));
            QVERIFY(near(get(m, "audio.spectral_centroid_hz")->value, raw(m, "audio.spectral_centroid_hz") / 11025.0, 1e-12));
            QVERIFY(near(get(m, "audio.rms_dbfs")->confidence, 0.1, 1e-12));
        }
    }
    // Half sine then digital silence: silence 0.5 +/- one 10 ms window, RMS 3.01 dB below the full sine.
    void halfSilence() {
        auto full = computeAudioDescriptors(clip(1.0, 1, sine));
        auto half = computeAudioDescriptors(clip(1.0, 1, [](double t) { return t < 0.5 ? sine(t) : 0.0; }));
        QVERIFY(near(raw(half, "audio.silence_fraction"), 0.5, 0.0101));
        QVERIFY(near(raw(full, "audio.rms_dbfs") - raw(half, "audio.rms_dbfs"), 10 * std::log10(2.0), 0.01));
        QVERIFY(near(raw(half, "audio.peak_dbfs"), raw(full, "audio.peak_dbfs"), 1e-12));
    }
    // Full-scale square wave: every sample clipped, crest factor 0 dB.
    void fullScaleSquare() {
        auto m = computeAudioDescriptors(clip(0.5, 2, [](double t) { return std::fmod(t * 100.0, 1.0) < 0.5 ? 1.0 : -1.0; }));
        QCOMPARE(raw(m, "audio.clipping_ratio"), 1.0);
        QCOMPARE(get(m, "audio.clipping_ratio")->value, 1.0);
        QVERIFY(near(raw(m, "audio.crest_factor_db"), 0.0, 1e-9));
        QVERIFY(near(raw(m, "audio.peak_dbfs"), 20 * std::log10(32767.0 / 32768.0), 1e-12));
        // one clipped sample in 1000 -> ratio 0.001, normalized 0.1
        PcmClip one = clip(1000.0 / 22050.0, 1, [](double) { return 0.25; });
        one.samples[10] = 32767;
        auto o = computeAudioDescriptors(one);
        QVERIFY(near(raw(o, "audio.clipping_ratio"), 0.001, 1e-15));
        QVERIFY(near(get(o, "audio.clipping_ratio")->value, 0.1, 1e-12));
    }
    // Unit clicks every 0.25 s over 2 s of silence: 8 transients -> 4 per second.
    void clickTrain() {
        PcmClip c = clip(2.0, 1, [](double) { return 0.0; });
        for (int k = 0; k < 8; ++k) c.samples[static_cast<std::size_t>(std::llround(k * 0.25 * 22050))] = 32767;
        auto m = computeAudioDescriptors(c);
        QCOMPARE(raw(m, "audio.transient_density"), 4.0);
        QVERIFY(near(get(m, "audio.transient_density")->value, 0.4, 1e-12));
        QVERIFY(raw(m, "audio.silence_fraction") > 0.9);
        // clicks closer than 50 ms collapse into one transient (refractory period)
        PcmClip close = clip(2.0, 1, [](double) { return 0.0; });
        close.samples[0] = 32767;
        close.samples[441] = 32767;  // 20 ms later
        QCOMPARE(raw(computeAudioDescriptors(close), "audio.transient_density"), 0.5);
    }
    // The preview is exactly the 16-bit WAV export of the renderer; decoding round-trips.
    void wavRoundTrip() {
        auto c = melody(0, evenNotes(4, 480, 240));
        auto buf = audio::render(c, audioPreviewOptions());
        QVERIFY(buf.ok());
        auto wav = audio::encodeWav16(buf.value());
        auto dec = decodePcm16Wav(wav);
        QVERIFY(dec.ok());
        auto pv = previewPcm(c);
        QVERIFY(pv.ok());
        QCOMPARE(dec.value().sampleRate, 22050);
        QCOMPARE(dec.value().channels, 2);
        QVERIFY(dec.value().samples == pv.value().samples);
        QVERIFY(pcmFromBuffer(buf.value()).samples == pv.value().samples);
        auto a = computeAudioDescriptors(dec.value()), b = computeAudioPreviewDescriptors(c);
        for (std::size_t i = 0; i < a.size(); ++i) QCOMPARE(a[i].raw, b[i].raw);
    }
    // US2: same notes, triangle (program 0) vs sawtooth (program 80): centroid moves, symbolic values do not.
    void timbreNotComposition() {
        auto notes = evenNotes(8, 480, 400);
        auto tri = melody(0, notes), saw = melody(80, notes);
        auto mt = computeAllMetrics(tri), ms = computeAllMetrics(saw);
        QCOMPARE(mt.size(), ms.size());
        int compared = 0;
        for (std::size_t i = 0; i < mt.size(); ++i) {
            if (findMetricSpec(mt[i].id)->family == "audio") continue;
            QCOMPARE(mt[i].id, ms[i].id);
            QCOMPARE(mt[i].unknown, ms[i].unknown);
            QCOMPARE(mt[i].raw, ms[i].raw);
            QCOMPARE(mt[i].value, ms[i].value);
            ++compared;
        }
        QCOMPARE(std::size_t(compared), metricCount() - 7);
        double ct = raw(mt, "audio.spectral_centroid_hz"), cs = raw(ms, "audio.spectral_centroid_hz");
        QVERIFY2(cs > ct * 1.5, (std::to_string(ct) + " vs " + std::to_string(cs)).c_str());
    }
    // US2: notes change, instrument fixed: transient density and symbolic onset metrics both move.
    void compositionChangesTransients() {
        auto four = melody(0, evenNotes(4, 480, 60)), eight = melody(0, evenNotes(8, 240, 60));
        auto a = computeAllMetrics(four), b = computeAllMetrics(eight);
        QVERIFY2(raw(b, "audio.transient_density") > raw(a, "audio.transient_density"),
                 (std::to_string(raw(a, "audio.transient_density")) + " vs " + std::to_string(raw(b, "audio.transient_density"))).c_str());
        QVERIFY(raw(a, "rhythm.ioi_median") != raw(b, "rhythm.ioi_median"));
    }
    void explanationNamesInstrumentSet() {
        auto m = computeAudioPreviewDescriptors(melody(0, evenNotes(4, 480, 240)));
        for (const auto& v : m) {
            QVERIFY2(v.explanation.find("midigenesis-osc-v1") != std::string::npos, v.id.c_str());
            QVERIFY2(v.explanation.find("not the composition") != std::string::npos, v.id.c_str());
        }
    }
    // US3: an empty composition renders only the silent tail.
    void silentAndEmpty() {
        auto m = computeAudioPreviewDescriptors(fxEmpty());
        QCOMPARE(raw(m, "audio.silence_fraction"), 1.0);
        QCOMPARE(raw(m, "audio.peak_dbfs"), -120.0);
        QCOMPARE(raw(m, "audio.clipping_ratio"), 0.0);
        for (const char* id : {"audio.rms_dbfs", "audio.crest_factor_db", "audio.transient_density", "audio.spectral_centroid_hz"}) {
            QVERIFY2(unknown(m, id), id);
            QVERIFY2(get(m, id)->explanation.rfind("unknown:", 0) == 0, id);
            QVERIFY2(get(m, id)->explanation.find("silent") != std::string::npos, id);
        }
        QVERIFY(unknown(computeAudioDescriptors(clip(1.0, 2, [](double) { return 0.0; })), "audio.rms_dbfs"));
    }
    void renderFailure() {
        auto c = melody(0, {{Tick(700) * 2 * 480, 480}});  // starts at 700 s (120 BPM): beyond the 600 s preview bound
        auto m = computeAudioPreviewDescriptors(c);
        QCOMPARE(m.size(), std::size_t(7));
        for (const auto& v : m) {
            QVERIFY2(v.unknown, v.id.c_str());
            QVERIFY2(v.explanation.find("audio.too_long") != std::string::npos, v.explanation.c_str());
        }
        QVERIFY(!previewPcm(c).ok());
    }
    void invalidClip() {
        PcmClip empty;
        PcmClip three = clip(0.1, 1, sine);
        three.channels = 3;
        three.samples.resize(three.samples.size() / 3 * 3);
        PcmClip slow = clip(0.1, 1, sine);
        slow.sampleRate = 1000;
        PcmClip ragged = clip(0.1, 2, sine);
        ragged.samples.pop_back();
        for (const PcmClip* p : {&empty, &three, &slow, &ragged}) {
            auto m = computeAudioDescriptors(*p);
            QCOMPARE(m.size(), std::size_t(7));
            for (const auto& v : m) QVERIFY2(v.unknown && v.explanation.rfind("unknown:", 0) == 0, v.id.c_str());
        }
    }
    void shortClip() {
        auto m = computeAudioDescriptors(clip(1000.0 / 22050.0, 1, sine));  // shorter than one 1024-frame block
        QVERIFY(unknown(m, "audio.spectral_centroid_hz"));
        QVERIFY(!unknown(m, "audio.rms_dbfs"));
    }
    void badWav() {
        QVERIFY(!decodePcm16Wav({}).ok());
        QVERIFY(!decodePcm16Wav(std::vector<std::uint8_t>(64, 0x41)).ok());
        audio::Buffer b;
        b.sampleRate = 22050;
        b.channels = 1;
        b.samples = {0.0f, 0.5f, -0.5f, 0.25f};
        auto wav = audio::encodeWav16(b);
        wav[34] = 8;  // bits per sample 8
        auto r = decodePcm16Wav(wav);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("wav.unsupported"));
        wav[34] = 16;
        auto ok = decodePcm16Wav(wav);
        QVERIFY(ok.ok());
        QCOMPARE(ok.value().samples.size(), std::size_t(4));
        QCOMPARE(int(ok.value().samples[1]), 16384);  // round(0.5 * 32767)
    }
    // Convergence T013: muted / non-soloed tracks are silent in the preview (track count kept, so panning is equal).
    void muteAndSolo() {
        auto withBass = [](bool muted, bool soloLead, bool bassNotes) {
            auto c = melody(0, evenNotes(4, 480, 240));
            Track b = fxTrack(c, TrackRole::Bass, 1);
            b.program = 33;
            b.muted = muted;
            if (bassNotes) for (int i = 0; i < 4; ++i) fxNote(c, b, Tick(i) * 480, 200, 36, 110);  // ends before the lead: same render length
            c.tracks.push_back(b);
            c.tracks[0].solo = soloLead;
            return c;
        };
        auto silentBass = computeAudioPreviewDescriptors(withBass(false, false, false));
        auto muted = computeAudioPreviewDescriptors(withBass(true, false, true));
        auto solo = computeAudioPreviewDescriptors(withBass(false, true, true));
        auto audible = computeAudioPreviewDescriptors(withBass(false, false, true));
        for (std::size_t i = 0; i < silentBass.size(); ++i) {
            QCOMPARE(muted[i].raw, silentBass[i].raw);
            QCOMPARE(solo[i].raw, silentBass[i].raw);
        }
        QVERIFY(raw(audible, "audio.rms_dbfs") > raw(silentBass, "audio.rms_dbfs"));
    }
    // Convergence T014: peak and clipping read every channel sample; level, silence and spectrum read the mono fold-down.
    void stereoChannels() {
        PcmClip c;
        c.sampleRate = 22050;
        c.channels = 2;
        for (int i = 0; i < 22050; ++i) {
            c.samples.push_back((i / 11) % 2 ? std::int16_t(32767) : std::int16_t(-32767));
            c.samples.push_back(0);
        }
        auto m = computeAudioDescriptors(c);
        QCOMPARE(raw(m, "audio.clipping_ratio"), 0.5);
        QVERIFY(near(raw(m, "audio.peak_dbfs"), 20 * std::log10(32767.0 / 32768.0), 1e-12));
        QVERIFY(near(raw(m, "audio.rms_dbfs"), 20 * std::log10(32767.0 / 32768.0 / 2), 1e-9));
        QVERIFY(near(raw(m, "audio.crest_factor_db"), 0.0, 1e-9));
    }
    void baselineUntouchedByAudio() {
        // the 39 frozen values do not depend on the audio family
        auto c = fxCMajorSong();
        auto base = computeMetrics(c);
        auto all = computeAllMetrics(c);
        for (std::size_t i = 0; i < base.size(); ++i) QCOMPARE(all[i].value, base[i].value);
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_audio, TestMetricAudio)
#include "test_metric_audio.moc"
