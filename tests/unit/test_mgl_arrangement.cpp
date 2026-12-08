// MG-154 MGL arrangement language: track roles, instrumentation, density, section-specific strategies and energy
// curves. Acceptance: the five-minute reference plan compiles with seven roles and exact boundaries (hand-computed
// oracle in tests/fixtures/mgl/arrangement/oracle.json). Slots are defined out of line (moc and raw strings).
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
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
Document parseOk(const std::string& text) {
    auto r = parseAny(text);
    if (!r.ok()) qFatal("parse failed: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
struct Compiled {
    Document doc;
    MusicalTimeline timeline;
    Arrangement arrangement;
    std::vector<Diagnostic> semantic;
};
Compiled compileOk(const Document& d) {
    auto sem = validateSemantics(d);
    if (!sem.ok()) qFatal("semantics failed: %s", describe(sem.diagnostics).c_str());
    auto tl = buildTimeline(d);
    if (!tl.ok()) qFatal("timeline failed: %s", describe(tl.diagnostics).c_str());
    auto a = compileArrangement(d, *tl.timeline);
    if (!a.ok()) qFatal("arrangement failed: %s", describe(a.diagnostics).c_str());
    return Compiled{d, *tl.timeline, *a.arrangement, sem.diagnostics};
}
const Document& reference() {
    static const Document d = parseOk(readFile(fixture("arrangement/five_minute.mgl")));
    return d;
}
Json oracle() { return Json::parse(readFile(fixture("arrangement/oracle.json"))).value(); }
bool near(double a, double b, double eps = 1e-6) { return std::fabs(a - b) <= eps; }
}  // namespace

class TestMglArrangement : public QObject {
    Q_OBJECT
private slots:
    // Foundational
    void textAndJsonAgree();
    void canonicalRoundtrip();
    // US1
    void referencePlanBoundaries();
    void referencePlanTracks();
    void skeletonRoundtrip();
    void mixedMeterBoundaries();
    void channelAssignment();
    void roleAndProgramDefaults();
    void plansWithoutSections();
    // US2
    void referencePlanCells();
    // US3
    void energyCurve();
    // Error paths, robustness
    void negativeManifest();
    void seededFuzz();
    void largePlanPerformance();
};

void TestMglArrangement::textAndJsonAgree() {
    const Document text = parseOk("MGL 1\nSECTION A 4 BARS { ENERGY 0.2 TO 0.6 }\nSECTION B 2 BARS\n"
                                  "TRACK T { ROLE lead; ENGINE contour_arch; INSTRUMENT synth_lead; DENSITY 0.4; PARAM rest = 0.1\n"
                                  "  IN A { ENGINE contour_wave; DENSITY 0.8; PARAM density = 2; VARIATION 0.3; MUTE }; IN B { MUTE } }");
    const Document json = parseOk(
        R"({"mgl_version":1,"sections":[{"name":"A","bars":4,"energy":0.2,"energy_to":0.6},{"name":"B","bars":2}],
            "tracks":[{"name":"T","role":"lead","engine":"contour_arch","instrument":"synth_lead","density":0.4,"params":{"rest":0.1},
                       "overrides":[{"section":"A","engine":"contour_wave","density":0.8,"params":{"density":2},"variation":0.3,"mute":true},
                                    {"section":"B","mute":true}]}]})");
    QVERIFY2(sameAst(text, json), (dumpCanonical(text) + "\n---\n" + dumpCanonical(json)).c_str());
    QCOMPARE(text.tracks[0].overrides.size(), std::size_t(2));
    QVERIFY(text.tracks[0].overrides[0].mute);
    QCOMPARE(*text.sections[0].energyTo, 0.6);
}

void TestMglArrangement::canonicalRoundtrip() {
    const std::string canon = dumpCanonical(reference());
    auto again = loadJson(canon);
    QVERIFY2(again.ok(), describe(again.diagnostics).c_str());
    QVERIFY(sameAst(reference(), *again.document));
    QCOMPARE(dumpCanonical(*again.document), canon);
    // A track without the new items serializes exactly as before.
    QCOMPARE(dumpCanonical(parseOk("MGL 1\nTRACK T { ROLE bass }")),
             std::string("{\n  \"mgl_version\": 1,\n  \"tracks\": [\n    {\n      \"name\": \"T\",\n      \"role\": \"bass\"\n    }\n  ]\n}\n"));
}

void TestMglArrangement::referencePlanBoundaries() {
    const Compiled c = compileOk(reference());
    QCOMPARE(countCode(c.semantic, "mgl.arr.instrument_role") + countCode(c.semantic, "mgl.arr.channel_conflict"), std::size_t(0));
    const Json o = oracle();
    const auto& a = c.arrangement;
    QCOMPARE(a.endTick, Tick(o["endTick"].asInt()));
    QVERIFY2(near(a.endSeconds, o["endSeconds"].asDouble()), std::to_string(a.endSeconds).c_str());
    const auto& want = o["sections"].asArray();
    QCOMPARE(a.sections.size(), want.size());
    for (std::size_t i = 0; i < want.size(); ++i) {
        const auto& w = want[i].asArray();
        const auto& s = a.sections[i];
        const std::string where = "section " + s.name;
        QVERIFY2(s.name == w[0].asString() && s.type == w[1].asString(), where.c_str());
        QVERIFY2(s.startBar == w[2].asInt() && s.bars == w[3].asInt(), where.c_str());
        QVERIFY2(s.startTick == w[4].asInt() && s.endTick == w[5].asInt(), where.c_str());
        QVERIFY2(near(s.startSeconds, w[6].asDouble()) && near(s.endSeconds, w[7].asDouble()), where.c_str());
        // Exact boundaries: every section starts and ends on a timeline bar start, contiguous with its neighbours.
        QCOMPARE(s.startTick, c.timeline.barStart(s.startBar).value());
        QCOMPARE(s.endTick, c.timeline.barStart(s.startBar + s.bars).value());
        if (i > 0) QCOMPARE(s.startTick, a.sections[i - 1].endTick);
    }
}

void TestMglArrangement::referencePlanTracks() {
    const Compiled c = compileOk(reference());
    const Json o = oracle();
    const auto& want = o["tracks"].asArray();
    QCOMPARE(c.arrangement.tracks.size(), want.size());
    std::set<TrackRole> roles;
    for (std::size_t i = 0; i < want.size(); ++i) {
        const auto& w = want[i].asArray();
        const auto& t = c.arrangement.tracks[i];
        const std::string where = "track " + t.name;
        QVERIFY2(t.name == w[0].asString() && roleName(t.role) == w[1].asString(), where.c_str());
        QVERIFY2(t.instrument == w[2].asString(), (where + " instrument " + t.instrument).c_str());
        QVERIFY2(t.channel == w[3].asInt(), (where + " channel " + std::to_string(t.channel)).c_str());
        QVERIFY2(t.program == w[4].asInt(), (where + " program " + std::to_string(t.program)).c_str());
        QVERIFY2(t.engine == w[5].asString(), where.c_str());
        roles.insert(t.role);
    }
    QCOMPARE(static_cast<std::int64_t>(roles.size()), o["distinctRoles"].asInt());
}

void TestMglArrangement::referencePlanCells() {
    const Compiled c = compileOk(reference());
    const Json o = oracle();
    const auto& a = c.arrangement;
    QCOMPARE(static_cast<std::int64_t>(a.cells.size()), o["cellCount"].asInt());
    for (const auto& [track, count] : o["cellsPerTrack"].asObject()) {
        const auto n = std::count_if(a.cells.begin(), a.cells.end(), [&](const ArrangementCell& x) { return a.tracks[x.track].name == track; });
        QVERIFY2(n == count.asInt(), track.c_str());
    }
    for (const auto& cw : o["cells"].asArray()) {
        const auto& w = cw.asArray();
        const std::string where = w[0].asString() + "/" + w[1].asString();
        const ArrangementCell* cell = a.cell(w[0].asString(), w[1].asString());
        QVERIFY2(cell, where.c_str());
        QVERIFY2(cell->engine == w[2].asString(), (where + " engine " + cell->engine).c_str());
        if (w[3].isNull()) QVERIFY2(!cell->density, where.c_str());
        else QVERIFY2(cell->density && near(*cell->density, w[3].asDouble(), 1e-12), where.c_str());
        QVERIFY2(cell->muted == w[4].asBool(), where.c_str());
        std::map<std::string, double> params;
        for (const auto& [k, v] : w[5].asObject()) params[k] = v.asDouble();
        QVERIFY2(cell->params == params, where.c_str());
        const auto& sec = a.sections[cell->section];
        QVERIFY2(cell->energyStart == sec.energyStart && cell->energyEnd == sec.energyEnd, where.c_str());
    }
    QVERIFY(!a.cell("PIANO", "CHORUS_A"));  // inactive section: no cell
    QCOMPARE(*a.cell("LEAD", "CHORUS_B")->variation, o["leadChorusBVariation"].asDouble());
    QVERIFY(!a.cell("LEAD", "VERSE_A")->variation);
}

void TestMglArrangement::skeletonRoundtrip() {
    const Compiled c = compileOk(reference());
    const Composition comp = arrangementSkeleton(c.arrangement, c.doc, c.timeline);
    QCOMPARE(comp.title, std::string("Five minute reference"));
    QCOMPARE(comp.sections.size(), c.arrangement.sections.size());
    for (std::size_t i = 0; i < comp.sections.size(); ++i) {
        const auto& s = comp.sections[i];
        const auto& as = c.arrangement.sections[i];
        QCOMPARE(s.label, as.name);
        QCOMPARE(s.bars, as.bars);
        QCOMPARE(comp.timeMap.barToTick(s.startBar), as.startTick);
        QCOMPARE(comp.timeMap.barToTick(s.startBar + s.bars), as.endTick);
    }
    QCOMPARE(comp.tracks.size(), std::size_t(7));
    for (std::size_t i = 0; i < comp.tracks.size(); ++i) {
        QCOMPARE(comp.tracks[i].role, c.arrangement.tracks[i].role);
        QCOMPARE(comp.tracks[i].channel, c.arrangement.tracks[i].channel - 1);
        QCOMPARE(comp.tracks[i].program, c.arrangement.tracks[i].program);
        QCOMPARE(comp.tracks[i].engine, c.arrangement.tracks[i].engine);
        QVERIFY(comp.tracks[i].notes.empty());
    }
    QCOMPARE(comp.tracks[0].channel, kPercussionChannel);
    QVERIFY(near(comp.timeMap.tickToSeconds(c.arrangement.endTick), 300.0));
    QCOMPARE(comp.key.tonic, 2);
    QCOMPARE(comp.key.scale, std::string("minor"));
    // Save/load keeps the skeleton unchanged.
    auto loaded = compositionFromJson(toJson(comp));
    QVERIFY2(loaded.ok(), loaded.ok() ? "" : loaded.error().message.c_str());
    QCOMPARE(toJson(loaded.value()).dump(2), toJson(comp).dump(2));
}

void TestMglArrangement::mixedMeterBoundaries() {
    // Independent arithmetic: 4/4 = 1920 ticks, 7/8 = 1680 ticks; 90 BPM until bar 3 then 120 BPM.
    const Compiled c = compileOk(parseOk("MGL 1\nMETER 4/4\nMETER 7/8 AT BAR 3\nTEMPO 90\nTEMPO 120 AT BAR 3\nSECTION A 2 BARS\nSECTION B 3 BARS\nTRACK T { ROLE pad }"));
    const auto& s = c.arrangement.sections;
    QCOMPARE(s[0].endTick, Tick(3840));
    QCOMPARE(s[1].startTick, Tick(3840));
    QCOMPARE(s[1].endTick, Tick(3840 + 3 * 1680));
    // 90 BPM is stored at MIDI resolution: round(60e6 / 90) = 666667 microseconds per quarter (MG-151 rule).
    QVERIFY2(near(s[0].endSeconds, 8 * 666667e-6), std::to_string(s[0].endSeconds).c_str());  // 8 quarters at 90 BPM
    QVERIFY(near(s[1].endSeconds, 8 * 666667e-6 + 10.5 * 0.5));                               // + 10.5 quarters at 120 BPM
    QVERIFY(near(c.arrangement.endSeconds, s[1].endSeconds));
    // With a pickup, section bar 1 starts after the pickup.
    const Compiled p = compileOk(parseOk("MGL 1\nPICKUP 1/4\nMETER 3/4\nSECTION A 2 BARS"));
    QCOMPARE(p.arrangement.sections[0].startTick, Tick(480));
    QCOMPARE(p.arrangement.sections[0].endTick, Tick(480 + 2 * 1440));
}

void TestMglArrangement::channelAssignment() {
    const Document d = parseOk("MGL 1\nTRACK A { ROLE lead; CHANNEL 1 }\nTRACK D { ROLE drums }\nTRACK P { ROLE percussion }\nTRACK B { ROLE bass }\n"
                               "TRACK C { ROLE pad; CHANNEL 1; PROGRAM 5 }\nTRACK E { ROLE piano }");
    const auto ch = assignChannels(d);
    QCOMPARE(ch.channels, (std::vector<int>{1, 10, 10, 2, 1, 3}));
    QCOMPARE(countCode(ch.diagnostics, "mgl.arr.channel_conflict"), std::size_t(1));  // A and C share 1 with different programs
    QVERIFY(!hasErrors(ch.diagnostics));
    // Fifteen melodic tracks fit (1..16 without 10); a sixteenth does not.
    std::string text = "MGL 1\n";
    for (int k = 0; k < 15; ++k) text += "TRACK T" + std::to_string(k) + " { ROLE lead }\n";
    QVERIFY(!hasErrors(assignChannels(parseOk(text)).diagnostics));
    QVERIFY(hasErrors(assignChannels(parseOk(text + "TRACK X { ROLE lead }\n")).diagnostics));
    QVERIFY(!hasErrors(assignChannels(parseOk(text + "TRACK DR { ROLE drums }\n")).diagnostics));
    // Validation only warns (plans with many tracks were valid before MG-154); compilation refuses.
    const Document many = parseOk(text + "TRACK X { ROLE lead }\n");
    auto sem = validateSemantics(many);
    QVERIFY(sem.ok());
    QCOMPARE(countCode(sem.diagnostics, "mgl.arr.too_many_tracks"), std::size_t(1));
    auto tl = buildTimeline(many);
    QVERIFY(tl.ok());
    auto refused = compileArrangement(many, *tl.timeline);
    QVERIFY(!refused.ok());
    QCOMPARE(countCode(refused.diagnostics, "mgl.arr.too_many_tracks"), std::size_t(1));
    QCOMPARE(refused.diagnostics[0].path, std::string("/tracks/15"));
}

void TestMglArrangement::roleAndProgramDefaults() {
    const Compiled c = compileOk(parseOk("MGL 1\nTRACK I { INSTRUMENT electric_bass }\nTRACK N { }\nTRACK R { ROLE strings; PROGRAM 7 }\nTRACK W { ROLE brass; INSTRUMENT violin }"));
    const auto& t = c.arrangement.tracks;
    QCOMPARE(t[0].role, TrackRole::Bass);  // role taken from the instrument
    QCOMPARE(t[0].program, 33);
    QCOMPARE(t[1].role, TrackRole::Other);
    QCOMPARE(t[1].instrument, std::string("choir"));
    QCOMPARE(t[1].program, 52);
    QCOMPARE(t[2].instrument, std::string("strings"));
    QCOMPARE(t[2].program, 7);  // explicit program wins
    QCOMPARE(countCode(c.semantic, "mgl.arr.instrument_role"), std::size_t(1));  // brass track with a violin: warning only
}

void TestMglArrangement::plansWithoutSections() {
    const Compiled c = compileOk(parseOk("MGL 1\nTRACK T { ROLE lead; ENGINE contour_arch }"));
    QVERIFY(c.arrangement.sections.empty());
    QVERIFY(c.arrangement.cells.empty());
    QCOMPARE(c.arrangement.endTick, Tick(0));
    QCOMPARE(c.arrangement.tracks.size(), std::size_t(1));
    QVERIFY(!c.arrangement.energyAtBar(1));
}

void TestMglArrangement::energyCurve() {
    const Compiled c = compileOk(reference());
    // F6-2: the oracle is named first; looping over oracle()["energy"].asArray() read a destroyed temporary (asArray
    // returns a reference into it), which crashed on Linux.
    const Json o = oracle();
    for (const auto& e : o["energy"].asArray()) {
        const int bar = static_cast<int>(e.asArray()[0].asInt());
        auto v = c.arrangement.energyAtBar(bar);
        QVERIFY2(v && near(*v, e.asArray()[1].asDouble(), 1e-12), ("bar " + std::to_string(bar)).c_str());
    }
    QCOMPARE(c.arrangement.barEnergy.size(), std::size_t(150));
    QVERIFY(!c.arrangement.energyAtBar(151));
    QVERIFY(!c.arrangement.energyAtBar(0));
    const Compiled one = compileOk(parseOk("MGL 1\nSECTION A 1 BARS { ENERGY 0.3 TO 0.9 }\nSECTION B 2 BARS"));
    QCOMPARE(*one.arrangement.energyAtBar(1), 0.3);
    QVERIFY(!one.arrangement.energyAtBar(2));
}

void TestMglArrangement::negativeManifest() {
    auto manifest = Json::parse(readFile(fixture("arrangement/cases.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 21);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        std::vector<Diagnostic> ds;
        auto parsed = parseAny(c["input"].asString());
        if (!parsed.ok()) ds = parsed.diagnostics;
        else ds = validateSemantics(*parsed.document).diagnostics;
        QVERIFY2(hasErrors(ds), (name + ": expected an error\n" + describe(ds)).c_str());
        for (const auto& e : c["expect"].asArray()) {
            const std::string want = e.asString();
            const auto at = want.find('@');
            const std::string code = want.substr(0, at);
            const auto it = std::find_if(ds.begin(), ds.end(), [&](const Diagnostic& d) {
                return d.code == code && (at == std::string::npos || d.path == want.substr(at + 1));
            });
            QVERIFY2(it != ds.end(), (name + ": missing " + want + "\n" + describe(ds)).c_str());
            if (c.contains("hint")) QVERIFY2(it->hint == c["hint"].asString(), (name + ": " + it->hint).c_str());
        }
    }
}

void TestMglArrangement::seededFuzz() {
    const std::vector<std::string> vocab = {"INSTRUMENT", "synth_lead", "DENSITY", "0.5", "IN", "A", "{", "}", ";", "MUTE", "ENGINE", "contour_arch",
                                            "PARAM", "rest", "=", "0.1", "VARIATION", "ROLE", "lead", "TO", "ENERGY", "0.9", "SECTIONS", "B"};
    std::mt19937 rng(154);
    int accepted = 0;
    for (int iter = 0; iter < 3000; ++iter) {
        std::string text = "MGL 1\nSECTION A 2 BARS { ENERGY 0.2";
        if (rng() % 3 == 0) text += " TO 0.8";
        text += " }\nSECTION B 2 BARS\nTRACK T { ROLE lead";
        const int n = rng() % 2 ? static_cast<int>(rng() % 10) : 0;
        for (int k = 0; k < n; ++k) text += " " + vocab[rng() % vocab.size()];
        if (rng() % 4) text += " }";
        auto r = parseText(text);
        if (!r.ok()) { QVERIFY(hasErrors(r.diagnostics)); continue; }
        ++accepted;
        const std::string canon = dumpCanonical(*r.document);
        auto again = loadJson(canon);
        QVERIFY2(again.ok() && dumpCanonical(*again.document) == canon, text.c_str());
        auto sem = validateSemantics(*r.document);
        if (!sem.ok()) continue;
        auto tl = buildTimeline(*r.document);
        if (tl.ok()) QVERIFY(compileArrangement(*r.document, *tl.timeline).ok());
    }
    QVERIFY(accepted > 50);
}

void TestMglArrangement::largePlanPerformance() {
    std::string text = "MGL 1\nMETER 4/4\nMETER 7/8 AT BAR 500\nTEMPO 100\nTEMPO 140 AT BAR 700\n";
    for (int s = 0; s < 32; ++s) text += "SECTION S" + std::to_string(s) + " 32 BARS { ENERGY 0.1 TO 0.9 }\n";
    for (int t = 0; t < 16; ++t)
        text += "TRACK T" + std::to_string(t) + " { ROLE " + (t == 0 ? "drums" : "lead") + "; ENGINE " + (t == 0 ? "drums_rock" : "contour_arch") +
                "; DENSITY 0.5; IN S3 { DENSITY 0.9 } }\n";
    const Document d = parseOk(text);
    QElapsedTimer timer;
    timer.start();
    const Compiled c = compileOk(d);
    const qint64 ms = timer.elapsed();
    QCOMPARE(c.arrangement.cells.size(), std::size_t(16 * 32));
    QCOMPARE(c.arrangement.barEnergy.size(), std::size_t(1024));
    QVERIFY2(ms < 2000, qPrintable(QString("compile took %1 ms").arg(ms)));
    qInfo("1024-bar 16-track arrangement (validation + timeline + compile): %lld ms", static_cast<long long>(ms));
}

MG_QTEST_GUILESS_MAIN(test_mgl_arrangement, TestMglArrangement)
#include "test_mgl_arrangement.moc"
