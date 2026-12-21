// MG-2550: the offline plan keeps a steady tempo range (one tempo at the midpoint) apart from a deliberate accelerando
// (start and end tempo in the plan, one rising tempo event per bar in the song). Timing is read through the exact tempo
// map (MG-513); no listening is claimed.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/ai/ai.h"
#include "midigenesis/generators/song.h"

using namespace mg;

namespace {
Composition songFor(const std::string& prompt, ai::SongPlan* planOut = nullptr) {
    const auto c = ai::compilePrompt(prompt);
    auto plan = ai::planFromConstraints(c, 7);
    if (!plan) qFatal("plan failed");
    if (planOut) *planOut = plan.value();
    auto song = gen::composeSong(ai::requestFromPlan(plan.value(), 7));
    if (!song) qFatal("compose failed: %s", song.error().message.c_str());
    return song.value();
}
int barsOf(const Composition& c) {
    int bars = 0;
    for (const auto& s : c.sections) bars = std::max(bars, s.startBar + s.bars);
    return bars;
}
}  // namespace

class TestPlanAccelerando : public QObject {
    Q_OBJECT
private slots:
    void accelerandoRisesPerBar();
    void steadyRangeUnchanged();
    void planJsonRoundTrip();
    void edgeCases();
};

void TestPlanAccelerando::accelerandoRisesPerBar() {
    ai::SongPlan plan;
    const std::string prompt = "trance, accelerando from 120 to 128 bpm";
    const Composition song = songFor(prompt, &plan);
    QCOMPARE(plan.tempo, 120.0);
    QVERIFY(plan.tempoEnd && *plan.tempoEnd == 128.0);
    const int bars = barsOf(song);
    QVERIFY(bars > 2);
    const auto& tempi = song.timeMap.tempos();
    QCOMPARE(int(tempi.size()), bars);  // one tempo event at every bar start
    for (int b = 0; b < bars; ++b) {
        QCOMPARE(tempi[b].tick, song.timeMap.barToTick(b));
        const double want = 120.0 + 8.0 * b / (bars - 1);
        QVERIFY2(std::abs(tempi[b].bpm() - want) < 0.01, qPrintable(QString("bar %1: %2 vs %3").arg(b).arg(tempi[b].bpm()).arg(want)));
        if (b > 0) QVERIFY(tempi[b].bpm() > tempi[b - 1].bpm());
    }
    QVERIFY(std::abs(tempi.front().bpm() - 120.0) < 1e-6);
    QVERIFY(std::abs(tempi.back().bpm() - 128.0) < 1e-6);
    double previous = 1e9;
    for (int b = 0; b < bars; ++b) {  // every bar is shorter than the one before it
        const double len = song.timeMap.tickToSeconds(song.timeMap.barToTick(b + 1)) - song.timeMap.tickToSeconds(song.timeMap.barToTick(b));
        QVERIFY(len < previous);
        previous = len;
    }
    const auto c = ai::compilePrompt(prompt);
    QCOMPARE(QString::fromStdString(ai::tempoAnnouncement(c, plan.tempo, plan.genre, plan.tempoEnd)),
             QString("prompt tempo: accelerando 120 to 128 BPM (stated \"120 to 128 bpm\")"));
    for (const char* other : {"trance, accel. 120-128 bpm", "trance speeding up 120-128 BPM", "Trance, ACCELERATING, 120 - 128 bpm"}) {
        ai::SongPlan p;
        songFor(other, &p);
        QVERIFY2(p.tempoEnd && p.tempo == 120.0 && *p.tempoEnd == 128.0, other);
    }
}

void TestPlanAccelerando::steadyRangeUnchanged() {
    ai::SongPlan plan;
    const Composition song = songFor("trance at 120-128 bpm", &plan);
    QCOMPARE(plan.tempo, 124.0);
    QVERIFY(!plan.tempoEnd);
    QCOMPARE(int(song.timeMap.tempos().size()), 1);
    QVERIFY(std::abs(song.timeMap.tempos().front().bpm() - 124.0) < 0.01);  // stored as whole microseconds per quarter
    QVERIFY(!ai::planToJson(plan).contains("tempo_end"));
    const auto c = ai::compilePrompt("trance at 120-128 bpm");
    QVERIFY(!c.tempoStart && !c.tempoEnd);
    QCOMPARE(QString::fromStdString(ai::tempoAnnouncement(c, plan.tempo, plan.genre, plan.tempoEnd)),
             QString("prompt tempo: 124 BPM (stated \"120-128 bpm\", midpoint of the range)"));
    // The constraints' tempo stays the midpoint for every other reader, also with an accelerando word.
    QCOMPARE(*ai::compilePrompt("trance, accelerando from 120 to 128 bpm").tempo, 124.0);
}

void TestPlanAccelerando::planJsonRoundTrip() {
    ai::SongPlan plan;
    songFor("trance, accelerando from 120 to 128 bpm", &plan);
    const Json j = ai::planToJson(plan);
    QCOMPARE(j["tempo_end"].asDouble(), 128.0);
    auto back = ai::planFromJson(j);
    QVERIFY(back.ok());
    QVERIFY(back.value().tempoEnd && *back.value().tempoEnd == 128.0);
    Json bad = j;
    bad["tempo_end"] = 250.0;
    auto r = ai::planFromJson(bad);
    QVERIFY(!r.ok());
    QCOMPARE(QString::fromStdString(r.error().code), QString("plan.tempo_end"));
    bad["tempo_end"] = "fast";
    QVERIFY(!ai::planFromJson(bad).ok());
}

void TestPlanAccelerando::edgeCases() {
    ai::SongPlan p;
    songFor("trance, accelerando, 120 bpm", &p);  // no range: steady
    QVERIFY(!p.tempoEnd);
    QCOMPARE(p.tempo, 120.0);
    songFor("trance, accelerando from 128 to 120 bpm", &p);  // a falling pair is no range: steady as before
    QVERIFY(!p.tempoEnd);
    songFor("trance, accelerator pedal, 120-128 bpm", &p);  // not a whole accelerando word
    QVERIFY(!p.tempoEnd);
    QCOMPARE(p.tempo, 124.0);
    // A plan whose end tempo equals its tempo is steady; a one-bar song keeps the start tempo.
    ai::SongPlan plan;
    songFor("trance at 120 bpm", &plan);
    plan.tempoEnd = plan.tempo;
    auto steady = gen::composeSong(ai::requestFromPlan(plan, 7));
    QVERIFY(steady.ok());
    QCOMPARE(int(steady.value().timeMap.tempos().size()), 1);
    plan.tempoEnd = 140;
    plan.sections = {{"a", "intro", 1, 0.5, ""}};
    auto one = gen::composeSong(ai::requestFromPlan(plan, 7));
    QVERIFY(one.ok());
    QCOMPARE(int(one.value().timeMap.tempos().size()), 1);
    QVERIFY(std::abs(one.value().timeMap.tempos().front().bpm() - 120.0) < 1e-6);
    auto req = ai::requestFromPlan(plan, 7);
    req.tempoEnd = 250;
    QVERIFY(!gen::composeSong(req).ok());
}

MG_QTEST_MAIN(test_plan_accelerando, TestPlanAccelerando)
#include "test_plan_accelerando.moc"
