// MG-151 MGL time and duration: exact bar/beat <-> tick conversion, note values with dots and tuplets, pickups,
// changing meter/tempo, agreement with the canonical score time map, composition JSON and MIDI roundtrip, and
// refusal of impossible times. Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/timeline.h"

using namespace mg;
using namespace mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
QString fixture(const QString& rel) { return QStringLiteral(MG_FIXTURE_DIR) + "/mgl/" + rel; }
std::string describe(const std::vector<Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
Document parseOk(const std::string& body) {
    auto r = parseText("MGL 1\n" + body);
    if (!r.ok()) qFatal("fixture text failed to parse: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
MusicalTimeline timelineOk(const std::string& body) {
    auto r = buildTimeline(parseOk(body));
    if (!r.ok()) qFatal("timeline failed: %s", describe(r.diagnostics).c_str());
    return *r.timeline;
}
Tick tickOf(const MusicalTimeline& tl, int bar, Rational beat) {
    auto t = tl.positionToTick(BeatPosition{bar, beat});
    if (!t.ok()) qFatal("position failed: %s", t.error().message.c_str());
    return t.value();
}
// Mixed-meter plan with a pickup that is not a whole beat of the first meter.
const char* kMixed = "PPQ 480\nPICKUP 1/8\nMETER 3/4\nMETER 7/8 AT BAR 5\nMETER 5/4 AT BAR 9\nMETER 2/2 AT BAR 13\n"
                     "TEMPO 90\nTEMPO 132 AT BAR 5 BEAT 3/2\nSECTION A 64 BARS";
}  // namespace

class TestMglTime : public QObject {
    Q_OBJECT
private slots:
    // US1
    void defaults();
    void positionTable();
    void durationTable();
    void exhaustiveTickRoundtrip();
    void gridPositionRoundtrip();
    // US2
    void pickupRepresentation();
    void scoreTimeMapAgreement();
    void compositionJsonRoundtrip();
    void midiRoundtrip();
    // US3
    void manifestCases();
    void resultErrorsAndHints();
    void largeBarsWithoutOverflow();
};

void TestMglTime::defaults() {
    auto r = buildTimeline(Document{});
    QVERIFY(r.ok());
    const auto& tl = *r.timeline;
    QCOMPARE(tl.ppq(), 480);
    QCOMPARE(tl.firstBar(), 1);
    QCOMPARE(tl.segments().size(), std::size_t(1));
    QCOMPARE(tl.segments()[0].numerator, 4);
    QCOMPARE(tl.segments()[0].denominator, 4);
    QCOMPARE(tl.tempos().size(), std::size_t(1));
    QCOMPARE(tl.tempos()[0].tick, Tick(0));
    QCOMPARE(tl.tempos()[0].microsPerQuarter, std::uint32_t(500000));
    QVERIFY(!tl.endBar().has_value());
}

void TestMglTime::positionTable() {
    auto tl = timelineOk("METER 4/4");
    QCOMPARE(tickOf(tl, 1, Rational(1)), Tick(0));
    QCOMPARE(tickOf(tl, 2, Rational(1)), Tick(1920));
    QCOMPARE(tickOf(tl, 2, Rational(5, 2)), Tick(2640));
    auto changing = timelineOk("METER 4/4\nMETER 7/8 AT BAR 9");
    QCOMPARE(tickOf(changing, 10, Rational(1)), Tick(8 * 1920 + 1680));
    QCOMPARE(changing.tickToPosition(17040).value(), (BeatPosition{10, Rational(1)}));
    auto sixEight = timelineOk("METER 6/8");
    QCOMPARE(sixEight.ticksPerBeat(1).value(), Tick(240));  // beat unit = eighth note
    QCOMPARE(tickOf(sixEight, 1, Rational(4)), Tick(720));
    auto tripletBeat = timelineOk("METER 4/4");
    QCOMPARE(tickOf(tripletBeat, 1, Rational(4, 3)), Tick(160));  // one triplet eighth after the downbeat
}

void TestMglTime::durationTable() {
    auto tl = timelineOk("PPQ 480");
    struct Case { const char* d; Tick ticks; };
    for (const Case& c : {Case{"1/4", 480}, Case{"1/8.", 360}, Case{"1/8t", 160}, Case{"1/16t5:4", 96}, Case{"1/2..", 1680}, Case{"1/4..", 840},
                          Case{"1/1", 1920}, Case{"3/8", 720}, Case{"1/4t5:4", 384}, Case{"1/32", 60}}) {
        auto v = tl.durationToTicks(Duration::parse(c.d).value());
        QVERIFY2(v.ok(), c.d);
        QCOMPARE(v.value(), c.ticks);
        QCOMPARE(tl.ticksToWholeNotes(c.ticks), Duration::parse(c.d).value().value());
    }
    auto coarse = timelineOk("PPQ 96");
    QCOMPARE(coarse.durationToTicks(Duration::parse("1/64").value()).value(), Tick(6));
    QCOMPARE(coarse.durationToTicks(Duration::parse("1/128").value()).value(), Tick(3));
    auto inexact = coarse.durationToTicks(Duration::parse("1/256").value());
    QVERIFY(!inexact.ok());
    QCOMPARE(inexact.error().code, std::string("mgl.time.inexact"));
}

void TestMglTime::exhaustiveTickRoundtrip() {
    auto tl = timelineOk(kMixed);
    const Tick end = tl.barStart(65).value();
    QVERIFY(end >= 100000);
    QElapsedTimer timer;
    timer.start();
    for (Tick t = 0; t < end; ++t) {
        auto p = tl.tickToPosition(t);
        QVERIFY(p.ok());
        auto back = tl.positionToTick(p.value());
        if (!back.ok() || back.value() != t) QFAIL(qPrintable(QString("tick %1 did not roundtrip").arg(t)));
    }
    QVERIFY2(timer.elapsed() < 5000, qPrintable(QString::number(timer.elapsed())));
}

void TestMglTime::gridPositionRoundtrip() {
    auto tl = timelineOk(kMixed);
    int checked = 0;
    for (int bar = tl.firstBar(); bar <= 64; ++bar) {
        const Tick start = bar == 0 ? 0 : tl.barStart(bar).value();
        const Tick len = tl.ticksPerBar(bar).value();
        const Tick tpb = tl.ticksPerBeat(bar).value();
        for (Tick step : {Tick(120), Tick(160)}) {  // sixteenth and triplet-eighth grids
            for (Tick off = 0; off < len; off += step) {
                // Independent oracle for the expected position: beat = 1 + offset / ticksPerBeat (pickup offset by the
                // missing start of the virtual bar 0).
                const Tick virtualOffset = bar == 0 ? tl.segments().front().ticksPerBar - len : 0;
                const BeatPosition expected{bar, Rational(1) + Rational(off + virtualOffset, tpb)};
                QCOMPARE(tl.tickToPosition(start + off).value(), expected);
                QCOMPARE(tl.positionToTick(expected).value(), start + off);
                ++checked;
            }
        }
    }
    QVERIFY(checked > 1500);
}

void TestMglTime::pickupRepresentation() {
    auto quarter = timelineOk("PICKUP 1/4\nMETER 4/4");
    QCOMPARE(quarter.firstBar(), 0);
    QCOMPARE(quarter.pickupTicks(), Tick(480));
    QCOMPARE(tickOf(quarter, 0, Rational(4)), Tick(0));
    QCOMPARE(tickOf(quarter, 1, Rational(1)), Tick(480));
    QCOMPARE(quarter.tickToPosition(0).value(), (BeatPosition{0, Rational(4)}));
    TimeMap tm = quarter.timeMap();
    QCOMPARE(tm.meters()[0].numerator, 1);
    QCOMPARE(tm.meters()[0].denominator, 4);
    QCOMPARE(tm.meters()[1].bar, 1);
    QCOMPARE(tm.meters()[1].numerator, 4);
    auto eighth = timelineOk(kMixed);
    TimeMap em = eighth.timeMap();
    QCOMPARE(em.meters()[0].numerator, 1);
    QCOMPARE(em.meters()[0].denominator, 8);
    QCOMPARE(tickOf(eighth, 0, Rational(7, 2)), Tick(0));  // 1/8 pickup in 3/4 starts on beat 3.5
}

void TestMglTime::scoreTimeMapAgreement() {
    for (const char* plan : {kMixed, "METER 4/4", "PICKUP 3/8\nMETER 6/8\nMETER 9/8 AT BAR 3\nTEMPO 70 AT BAR 0 BEAT 4\nTEMPO 80 AT BAR 2 BEAT 3",
                             "PPQ 960\nMETER 5/16\nMETER 3/2 AT BAR 2\nTEMPO 61.5"}) {
        auto tl = timelineOk(plan);
        TimeMap tm = tl.timeMap();
        QVERIFY2(tm.validate().ok(), plan);
        QCOMPARE(tm.ppq(), tl.ppq());
        for (int bar = tl.firstBar(); bar <= 70; ++bar) {
            const Tick expected = bar == 0 ? 0 : tl.barStart(bar).value();
            QCOMPARE(tm.barToTick(tl.scoreBar(bar)), expected);
            QCOMPARE(tm.ticksPerBar(tl.scoreBar(bar)), tl.ticksPerBar(bar).value());
        }
        QCOMPARE(tm.tempos().size(), tl.tempos().size());
        for (std::size_t i = 0; i < tl.tempos().size(); ++i) {
            QCOMPARE(tm.tempos()[i].tick, tl.tempos()[i].tick);
            QCOMPARE(tm.tempos()[i].microsPerQuarter, tl.tempos()[i].microsPerQuarter);
        }
    }
    auto tl = timelineOk(kMixed);
    QCOMPARE(tl.tempos()[0].microsPerQuarter, TempoChange::microsFromBpm(90.0));
    QCOMPARE(tl.tempos()[1].tick, Tick(240 + 4 * 1440 + 120));
    QCOMPARE(tl.tempos()[1].microsPerQuarter, TempoChange::microsFromBpm(132.0));
}

namespace {
Composition compositionAt(const MusicalTimeline& tl) {
    Composition c;
    c.timeMap = tl.timeMap();
    Track t;
    t.id = c.allocateId();
    t.role = TrackRole::Lead;
    t.name = "lead";
    const BeatPosition starts[] = {{0, Rational(7, 2)}, {1, Rational(1)}, {5, Rational(3, 2)}, {9, Rational(9, 2)}, {13, Rational(4, 3)}, {20, Rational(2)}};
    int pitch = 60;
    for (const auto& p : starts) {
        Note n;
        n.id = c.allocateId();
        n.start = tl.positionToTick(p).value();
        n.duration = tl.durationToTicks(Duration::parse("1/8t").value()).value();
        n.pitch = pitch++;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
void compareMaps(const TimeMap& a, const TimeMap& b) {
    QCOMPARE(a.ppq(), b.ppq());
    QCOMPARE(a.meters().size(), b.meters().size());
    for (std::size_t i = 0; i < a.meters().size(); ++i) {
        QCOMPARE(a.meters()[i].bar, b.meters()[i].bar);
        QCOMPARE(a.meters()[i].numerator, b.meters()[i].numerator);
        QCOMPARE(a.meters()[i].denominator, b.meters()[i].denominator);
    }
    QCOMPARE(a.tempos().size(), b.tempos().size());
    for (std::size_t i = 0; i < a.tempos().size(); ++i) {
        QCOMPARE(a.tempos()[i].tick, b.tempos()[i].tick);
        QCOMPARE(a.tempos()[i].microsPerQuarter, b.tempos()[i].microsPerQuarter);
    }
}
}  // namespace

void TestMglTime::compositionJsonRoundtrip() {
    auto tl = timelineOk(kMixed);
    const Composition c = compositionAt(tl);
    auto back = compositionFromJson(Json::parse(toJson(c).dump()).value());
    QVERIFY(back.ok());
    compareMaps(back.value().timeMap, c.timeMap);
    QCOMPARE(back.value().tracks[0].notes, c.tracks[0].notes);
}

void TestMglTime::midiRoundtrip() {
    auto tl = timelineOk(kMixed);
    const Composition c = compositionAt(tl);
    auto smf = midi::readSmf(midi::writeSmf(midi::compositionToSmf(c)));
    QVERIFY(smf.ok());
    midi::ImportReport rep;
    auto back = midi::smfToComposition(smf.value(), rep);
    QVERIFY(back.ok());
    compareMaps(back.value().timeMap, c.timeMap);
    std::vector<Tick> want, got;
    for (const auto& n : c.tracks[0].notes) want.push_back(n.start);
    for (const auto& t : back.value().tracks)
        for (const auto& n : t.notes) got.push_back(n.start);
    std::sort(got.begin(), got.end());
    QCOMPARE(got, want);
    // Every imported note start maps back to its musical position.
    QCOMPARE(tl.tickToPosition(got[3]).value(), (BeatPosition{9, Rational(9, 2)}));
}

void TestMglTime::manifestCases() {
    auto manifest = Json::parse(readFile(fixture("time/cases.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 14);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        auto r = buildTimeline(parseOk(c["input"].asString()));
        std::vector<std::string> got, want;
        for (const auto& d : r.diagnostics) got.push_back(d.code + "@" + d.path);
        for (const auto& e : c["expect"].asArray()) want.push_back(e.asString());
        std::sort(got.begin(), got.end());
        std::sort(want.begin(), want.end());
        QVERIFY2(got == want, qPrintable(QString::fromStdString(name + ":\n" + describe(r.diagnostics))));
        QCOMPARE(r.ok(), want.empty());
        for (const auto& d : r.diagnostics) {
            QVERIFY2(!d.message.empty() && !d.hint.empty(), name.c_str());
            QVERIFY2(d.location.known(), name.c_str());  // text plans carry statement locations
        }
    }
}

void TestMglTime::resultErrorsAndHints() {
    auto tl = timelineOk("PICKUP 1/4\nMETER 4/4");
    QCOMPARE(tl.positionToTick({0, Rational(3)}).error().code, std::string("mgl.time.before_start"));
    QCOMPARE(tl.positionToTick({1, Rational(5)}).error().code, std::string("mgl.time.beat_out_of_bar"));
    QCOMPARE(tl.positionToTick({-1, Rational(1)}).error().code, std::string("mgl.time.bar_range"));
    QCOMPARE(tl.positionToTick({1, Rational(1, 2)}).error().code, std::string("mgl.time.beat_out_of_bar"));
    QCOMPARE(tl.tickToPosition(-1).error().code, std::string("mgl.time.negative_tick"));
    auto noPickup = timelineOk("METER 4/4");
    QCOMPARE(noPickup.positionToTick({0, Rational(4)}).error().code, std::string("mgl.time.bar_range"));
    auto r = buildTimeline(parseOk("PPQ 96\nTHEME T { MOTIF C4; RHYTHM 1/8t5 }"));
    QVERIFY(!r.ok());
    QVERIFY2(r.diagnostics[0].hint.find("480") != std::string::npos, r.diagnostics[0].hint.c_str());
    auto coarse = timelineOk("PPQ 24");
    auto off = coarse.positionToTick({2, Rational(8, 7)});
    QCOMPARE(off.error().code, std::string("mgl.time.inexact"));
}

void TestMglTime::largeBarsWithoutOverflow() {
    auto tl = timelineOk("METER 4/4\nMETER 7/8 AT BAR 500000");
    const Tick t = tickOf(tl, kMaxBar, Rational(7, 2));
    QCOMPARE(t, Tick(499999) * 1920 + Tick(500000) * 1680 + Tick(600));
    QCOMPARE(tl.tickToPosition(t).value(), (BeatPosition{kMaxBar, Rational(7, 2)}));
    QCOMPARE(tl.positionToTick({kMaxBar + 1, Rational(1)}).error().code, std::string("mgl.time.bar_range"));
}

MG_QTEST_GUILESS_MAIN(test_mgl_time, TestMglTime)
#include "test_mgl_time.moc"
