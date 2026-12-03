// MG-092 audio evaluation, MG-093 blind listening, MG-094 preference learning (written before implementation).
// No human listening is simulated: sessions are exercised with scripted test choices only.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

#include <set>

#include "midigenesis/analysis/listening.h"
#include "midigenesis/export/audio.h"

using namespace mg;

namespace {
Composition notesFixture(int count, Tick spacing, int velocity = 100) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t; t.id = c.allocateId(); t.role = TrackRole::Piano; t.channel = 0;
    for (int i = 0; i < count; ++i) t.notes.push_back({c.allocateId(), Tick(i) * spacing, spacing / 2, 60 + (i % 5) * 2, velocity});
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestAudioListening : public QObject {
    Q_OBJECT
private slots:
    void describeHandlesMonoAndTinySampleRates() {
        // A mono buffer must be read per frame (no stereo stride past the end) and match its duplicated-stereo twin.
        audio::Buffer mono;
        mono.channels = 1;
        mono.sampleRate = 16000;
        for (int i = 0; i < 16000; ++i) mono.samples.push_back(static_cast<float>(0.5 * std::sin(i * 0.05)));
        audio::Buffer stereo;
        stereo.channels = 2;
        stereo.sampleRate = 16000;
        for (float s : mono.samples) { stereo.samples.push_back(s); stereo.samples.push_back(s); }
        const auto dm = audio::describe(mono), ds = audio::describe(stereo);
        QCOMPARE(dm.peakDbfs, ds.peakDbfs);
        QCOMPARE(dm.rmsDbfs, ds.rmsDbfs);
        QCOMPARE(dm.loudnessDbfs.size(), ds.loudnessDbfs.size());
        // A sample rate below 200 Hz must not produce a zero analysis step (previously an endless loop).
        audio::Buffer tiny;
        tiny.channels = 1;
        tiny.sampleRate = 8;
        tiny.samples.assign(64, 0.25f);
        QVERIFY(!audio::describe(tiny).loudnessDbfs.empty());
    }
    void renderDeterministicWithExactTiming() {
        auto c = notesFixture(8, 960);  // half-note spacing at 120 BPM = 1.0 s
        auto a = audio::render(c), b = audio::render(c);
        QVERIFY(a.ok());
        QCOMPARE(a.value().samples, b.value().samples);  // repeatable
        double expected = c.timeMap.tickToSeconds(c.endTick()) + 1.0;
        QVERIFY(std::abs(a.value().seconds() - expected) < 1.0 / 44100 * 2);
        auto d = audio::describe(a.value());
        QCOMPARE(d.instrumentSet, std::string(audio::kInstrumentSetId));
        QCOMPARE(d.onsetsSeconds.size(), std::size_t(8));
        std::string got; for (double o : d.onsetsSeconds) got += std::to_string(o).substr(0, 6) + " ";
        for (std::size_t i = 0; i < 8; ++i) QVERIFY2(std::abs(d.onsetsSeconds[i] - c.timeMap.tickToSeconds(Tick(i) * 960)) < 0.03, got.c_str());  // deterministic sample timing
        QVERIFY(d.rmsDbfs > -60 && d.peakDbfs <= 0);
    }
    void clippingDetectedOnlyWithoutLimiter() {
        auto loud = notesFixture(4, 480, 127);
        for (int k = 0; k < 7; ++k) { auto extra = loud.tracks[0]; extra.id = loud.allocateId(); for (auto& n : extra.notes) { n.id = loud.allocateId(); n.pitch += 3 * (k + 1); } loud.tracks.push_back(extra); }
        audio::RenderOptions hot; hot.masterGain = 2.0; hot.limiter = false;
        auto raw = audio::describe(audio::render(loud, hot).value());
        QVERIFY(raw.clippedSamples > 0);
        hot.limiter = true;
        auto lim = audio::describe(audio::render(loud, hot).value());
        QCOMPARE(lim.clippedSamples, std::size_t(0));
        QVERIFY(lim.peakDbfs < 0.0);
    }
    void renderBoundsAndMute() {
        Composition empty;
        QVERIFY(audio::render(empty).ok());
        auto c = notesFixture(4, 480);
        c.tracks[0].muted = true;
        auto d = audio::describe(audio::render(c).value());
        QVERIFY(d.peakDbfs < -100);
        audio::RenderOptions tiny; tiny.maxSeconds = 0.5;
        QVERIFY(!audio::render(notesFixture(16, 960), tiny).ok());
        audio::RenderOptions badRate; badRate.sampleRate = 1000;
        QVERIFY(!audio::render(c, badRate).ok());
    }
    void blindSessionHidesIdentity() {
        std::vector<listening::Stimulus> st = {{"cand-rule", "algorithmic:contour_arch", "a.wav"}, {"cand-evo", "evolution", "b.wav"}, {"cand-hyb", "hybrid", "c.wav"}};
        auto s = listening::ListeningSession::create(st, 6, 42);
        QVERIFY(s.ok());
        QCOMPARE(s.value().trials().size(), std::size_t(6));
        for (auto& t : s.value().trials()) {
            QVERIFY(t.leftToken != t.rightToken);
            for (auto& tok : {t.leftToken, t.rightToken}) {
                auto p = s.value().presentation(tok);
                for (const char* secret : {"cand-", "algorithmic", "evolution", "hybrid"}) QVERIFY2(p.find(secret) == std::string::npos, p.c_str());
            }
        }
        auto s2 = listening::ListeningSession::create(st, 6, 42).value();
        QCOMPARE(s2.trials()[3].leftToken, s.value().trials()[3].leftToken);  // reproducible randomization
        auto session = s.value();
        for (auto& t : session.trials()) QVERIFY(session.record({t.index, t.leftToken, {{"overall", 4}, {"originality", 3}}, ""}).ok());
        QVERIFY(!session.record({99, "x", {}, ""}).ok());
        QVERIFY(!session.record({0, session.trials()[0].leftToken, {{"overall", 9}}, ""}).ok());  // rubric 1..5
        QTemporaryDir dir;
        std::string path = dir.filePath("session.json").toStdString();
        QVERIFY(session.save(path).ok());
        auto loaded = listening::ListeningSession::load(path);
        QVERIFY(loaded.ok());
        QCOMPARE(loaded.value().choices().size(), session.choices().size());
        auto anon = session.exportAnonymized().dump();
        for (const char* secret : {"cand-rule", "algorithmic", "evolution", "hybrid", "a.wav"}) QVERIFY2(anon.find(secret) == std::string::npos, secret);
        QCOMPARE(loaded.value().resolvedPairs().size(), std::size_t(6));
        QVERIFY(listening::ListeningSession::rubric().size() >= 4);
    }
    void preferencesChangeRankingAndReset() {
        auto profile = analysis::weightProfileFor("ambient").value();
        listening::PreferenceModel model(profile);
        auto mk = [](double synco, double steps) {
            return std::vector<analysis::MetricResult>{{"rhythm.syncopation", analysis::MetricCategory::Rhythm, synco, 1, false, ""},
                                                       {"melody.stepwise_ratio", analysis::MetricCategory::Melody, steps, 1, false, ""}};
        };
        auto A = mk(0.8, 0.3), B = mk(0.1, 0.9);
        double a0 = model.score(A), b0 = model.score(B);
        std::vector<std::pair<std::vector<analysis::MetricResult>, std::vector<analysis::MetricResult>>> prefs;
        for (int i = 0; i < 30; ++i) prefs.push_back({mk(0.7 + 0.01 * (i % 10), 0.3), mk(0.1, 0.8)});  // user prefers syncopation
        model.train(prefs);
        QVERIFY(model.trainedPairs() == 30);
        QVERIFY(model.score(A) - model.score(B) > a0 - b0);  // synthetic preferences alter ranking
        QVERIFY(model.score(A) > model.score(B));
        auto exported = model.exportJson();
        listening::PreferenceModel other(profile);
        QVERIFY(other.importJson(exported).ok());
        QCOMPARE(other.score(A), model.score(A));
        model.reset();
        QCOMPARE(model.score(A), a0);  // reset restores baseline
        QCOMPARE(model.score(B), b0);
        QVERIFY(!other.importJson(Json::parse("[1]").value()).ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_audio_listening, TestAudioListening)
#include "test_audio_listening.moc"
