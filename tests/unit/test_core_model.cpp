// MG-011 time model, MG-012 note/track model, MG-013 schema, MG-019 random streams.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>

#include "midigenesis/core/json.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

class TestCoreModel : public QObject {
    Q_OBJECT
private slots:
    // ---- MG-011 ----
    void barBoundariesMultipleMeters() {
        TimeMap tm(480);
        tm.setMeter(0, 4, 4);
        tm.setMeter(2, 3, 4);
        tm.setMeter(4, 7, 8);
        tm.setMeter(6, 6, 8);
        QCOMPARE(tm.barToTick(0), Tick(0));
        QCOMPARE(tm.barToTick(1), Tick(1920));
        QCOMPARE(tm.barToTick(2), Tick(3840));
        QCOMPARE(tm.barToTick(3), Tick(3840 + 1440));
        QCOMPARE(tm.barToTick(4), Tick(3840 + 2880));
        QCOMPARE(tm.ticksPerBar(4), Tick(7 * 240));
        QCOMPARE(tm.barToTick(6), Tick(6720 + 2 * 1680));
        for (int bar = 0; bar < 12; ++bar) {  // round trip
            auto pos = tm.tickToBar(tm.barToTick(bar));
            QCOMPARE(pos.bar, bar);
            QCOMPARE(pos.tickInBar, Tick(0));
            auto mid = tm.tickToBar(tm.barToTick(bar) + tm.ticksPerBar(bar) / 2);
            QCOMPARE(mid.bar, bar);
        }
    }
    void tempoDerivedDurations() {
        TimeMap tm(480);
        tm.setTempo(0, 128.0);
        // 160 bars of 4/4 at 128 BPM = 640 beats = 300 s
        QVERIFY(qAbs(tm.tickToSeconds(tm.barToTick(160)) - 300.0) < 1e-3);
        tm.setTempo(tm.barToTick(80), 64.0);
        double expected = 150.0 + 300.0;  // second half twice as slow
        QVERIFY(qAbs(tm.tickToSeconds(tm.barToTick(160)) - expected) < 1e-2);
        QCOMPARE(tm.secondsToTick(tm.tickToSeconds(123456)), Tick(123456));
    }
    void rationalBeats() {
        TimeMap tm(480);
        QCOMPARE(tm.quartersToTick(Rational(3, 2)), Tick(720));
        QCOMPARE(tm.quartersToTick(Rational(1, 3)), Tick(160));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, tm.quartersToTick(Rational(1, 7)));
        QCOMPARE(Rational(2, 4), Rational(1, 2));
    }
    void invalidTimeInputs() {
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, TimeMap(0));
        TimeMap tm(480);
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, tm.setMeter(1, 4, 3));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, tm.setTempo(0, 0.0));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, tm.setTempo(0, -5.0));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, tm.setTempo(-1, 120.0));
    }

    // ---- MG-012 ----
    void noteValidation() {
        Composition c;
        Track t;
        t.id = c.allocateId();
        t.role = TrackRole::Lead;
        t.channel = 0;
        auto mk = [&](int pitch, int vel, Tick start, Tick dur) {
            Note n; n.id = c.allocateId(); n.pitch = pitch; n.velocity = vel; n.start = start; n.duration = dur; return n;
        };
        t.notes = {mk(128, 90, 0, 10), mk(60, 0, 0, 10), mk(60, 90, -5, 10), mk(61, 90, 0, 0)};
        c.tracks.push_back(t);
        auto d = validateComposition(c);
        auto has = [&](const char* code) { return std::any_of(d.begin(), d.end(), [&](const Diagnostic& x) { return x.code == code; }); };
        QVERIFY(has("score.invalid_pitch"));
        QVERIFY(has("score.invalid_velocity"));
        QVERIFY(has("score.negative_time"));
        QVERIFY(has("score.invalid_duration"));
    }
    void overlapPolicies() {
        Track t;
        t.notes = {{1, 0, 480, 60, 90}, {2, 240, 480, 60, 90}};
        Track copy = t;
        QVERIFY(!applyOverlapPolicy(copy, OverlapPolicy::Reject).ok());
        QVERIFY(applyOverlapPolicy(copy, OverlapPolicy::TruncatePrevious).ok());
        QCOMPARE(copy.notes[0].duration, Tick(240));
        Composition c;
        t.id = 99; t.notes[0].id = 100; t.notes[1].id = 101;
        c.tracks.push_back(t);
        ValidationOptions opt;
        opt.overlap = OverlapPolicy::Reject;
        const auto found = validateComposition(c, opt);
        QVERIFY(hasErrors(found));
        // MG-018 SC-002: the code a person and a script see
        QVERIFY(std::any_of(found.begin(), found.end(), [](const Diagnostic& d) { return d.severity == Severity::Error && d.code == "score.overlap"; }));
        opt.overlap = OverlapPolicy::Allow;
        QVERIFY(!hasErrors(validateComposition(c, opt)));
    }
    void percussionChannelMapping() {
        Composition c;
        for (int i = 0; i < 16; ++i) {
            Track t;
            t.id = c.allocateId();
            t.role = i == 0 ? TrackRole::Drums : TrackRole::Lead;
            c.tracks.push_back(t);
        }
        QVERIFY(assignChannels(c).ok());
        QCOMPARE(c.tracks[0].channel, kPercussionChannel);
        for (std::size_t i = 1; i < c.tracks.size(); ++i) QVERIFY(c.tracks[i].channel != kPercussionChannel);
        Track extra; extra.id = c.allocateId(); extra.role = TrackRole::Pad;
        c.tracks.push_back(extra);
        auto st = assignChannels(c);
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QString("score.channels_exhausted"));
        Composition d;
        Track dr; dr.id = 1; dr.role = TrackRole::Drums; dr.channel = 3;
        d.tracks.push_back(dr);
        QVERIFY(hasErrors(validateComposition(d)));
    }

    // ---- MG-013 ----
    void schemaRoundTripDeterministic() {
        Composition c;
        c.title = "Fixture";
        c.seed = 42;
        c.key = {2, "minor"};
        c.keyChanges = {{4, {5, "major"}}, {8, {2, "minor"}}};
        c.timeMap.setTempo(0, 128);
        c.timeMap.setMeter(4, 3, 4);
        c.sections = {{"intro", "intro", 0, 4, 0.2, 0.1, false}, {"theme", "chorus", 4, 8, 0.8, 0.6, true}};
        c.chords = {{0, 1920, "Dm", "i", 2, {2, 5, 9}, -1, false}};
        c.motifs = {{"m1", {0, 2, 4}, {240, 240, 480}, "test"}};
        Track t; t.id = c.allocateId(); t.name = "lead"; t.role = TrackRole::Lead;
        t.notes.push_back({c.allocateId(), 0, 480, 62, 100, Articulation::Accent, true, "m1"});
        t.controls.push_back({0, ControlType::ControlChange, 64, 127});
        c.tracks.push_back(t);
        c.metadata["generator"] = "test";
        std::string a = toJson(c).dump();
        auto back = compositionFromJson(Json::parse(a).value());
        QVERIFY(back.ok());
        QCOMPARE(QString::fromStdString(toJson(back.value()).dump()), QString::fromStdString(a));
        QVERIFY(back.value().key == c.key && back.value().keyChanges == c.keyChanges);
        QCOMPARE(back.value().tracks[0].notes[0], c.tracks[0].notes[0]);
        QCOMPARE(back.value().timeMap.barToTick(5), c.timeMap.barToTick(5));
    }
    void schemaMigrationAndRefusal() {
        auto v0 = Json::parse(R"({"schema":"midigenesis.composition","schemaVersion":0,"bpm":100,"ppq":96,"title":"old","tracks":[]})").value();
        auto c = compositionFromJson(v0);
        QVERIFY(c.ok());
        QCOMPARE(c.value().timeMap.ppq(), 96);
        QCOMPARE(c.value().timeMap.microsAt(0), 600000u);
        auto future = Json::parse(R"({"schema":"midigenesis.composition","schemaVersion":99})").value();
        auto f = compositionFromJson(future);
        QVERIFY(!f.ok());
        QCOMPARE(QString::fromStdString(f.error().code), QString("schema.unknown_version"));
        QVERIFY(!compositionFromJson(Json::parse(R"({"schema":"other","schemaVersion":1})").value()).ok());
        QVERIFY(!compositionFromJson(Json::parse(R"([1,2])").value()).ok());
    }
    void jsonParserNegative() {
        QVERIFY(!Json::parse("{").ok());
        QVERIFY(!Json::parse("[1,]").ok());
        QVERIFY(!Json::parse(R"({"a":1,"a":2})").ok());
        QVERIFY(!Json::parse("\"\\ud800\"").ok());
        std::string deep(200, '[');
        QVERIFY(!Json::parse(deep).ok());
        Json::Limits lim; lim.maxBytes = 4;
        QVERIFY(!Json::parse("[1,2,3]", lim).ok());
        auto u = Json::parse("\"\\u00e9\\ud83c\\udfb5\"");
        QVERIFY(u.ok());
        QCOMPARE(u.value().asString(), std::string("\xC3\xA9\xF0\x9F\x8E\xB5"));
        QCOMPARE(Json::parse("1.5").value().dump(), std::string("1.5"));
        QCOMPARE(Json::parse(R"({"b":1,"a":2})").value().dump(), std::string(R"({"a":2,"b":1})"));
    }

    // ---- MG-019 ----
    void randomDeterminism() {
        RandomStream a(1234), b(1234);
        for (int i = 0; i < 1000; ++i) QCOMPARE(a.next(), b.next());
        RandomStream root(7);
        auto s1 = root.substream("melody");
        RandomStream root2(7);
        root2.next(); root2.next();  // draws on parent must not affect substreams
        auto s2 = root2.substream("melody");
        for (int i = 0; i < 100; ++i) QCOMPARE(s1.next(), s2.next());
        QVERIFY(root.substream("melody").next() != root.substream("bass").next());
        // Reference values pin the algorithm across compilers/platforms.
        RandomStream ref(0);
        QCOMPARE(ref.next(), 0x99EC5F36CB75F2B4ull);
    }
    void identicalSeedYieldsIdenticalCanonicalMidi() {
        // MG-019 acceptance: same seed/config/version -> byte-identical canonical MIDI; different seed differs.
        auto render = [](std::uint64_t seed) {
            Composition c;
            c.seed = seed;
            RandomStream root(seed);
            for (const char* role : {"lead", "bass"}) {
                auto rng = root.substream(role);
                Track t; t.id = c.allocateId(); t.role = std::string(role) == "lead" ? TrackRole::Lead : TrackRole::Bass;
                t.channel = t.role == TrackRole::Lead ? 0 : 1;
                Tick pos = 0;
                for (int i = 0; i < 64; ++i) {
                    Tick dur = 120 * rng.range(1, 4);
                    t.notes.push_back({c.allocateId(), pos, dur, rng.range(48, 84), rng.range(60, 120)});
                    pos += dur;
                }
                c.tracks.push_back(t);
            }
            return midi::writeSmf(midi::compositionToSmf(c));
        };
        QCOMPARE(render(2026), render(2026));
        QVERIFY(render(2026) != render(2027));
    }
    void randomDistributions() {
        RandomStream r(99);
        int counts[6] = {};
        for (int i = 0; i < 60000; ++i) counts[r.range(0, 5)]++;
        for (int c : counts) QVERIFY(c > 9400 && c < 10600);
        QCOMPARE(r.weighted({0.0, -1.0}), -1);
        QCOMPARE(r.weighted({0.0, 5.0, 0.0}), 1);
        double sum = 0;
        for (int i = 0; i < 20000; ++i) sum += r.gaussian();
        QVERIFY(qAbs(sum / 20000) < 0.05);
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, r.below(0));
    }
};

MG_QTEST_GUILESS_MAIN(test_core_model, TestCoreModel)
#include "test_core_model.moc"
