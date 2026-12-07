// MG-158 MGL decompiler: composition / MIDI -> editable MGL plan with exact-note fallbacks.
// Acceptance: supported events roundtrip (compile(decompile(c)) has the same supported events as c); unsupported expressive
// events are reported with counts. The rich fixture, its expected plan text and expected report are hand-written
// (tests/fixtures/mgl/decompile/). Slots are defined out of line (moc and raw strings).
// Version note MG-665 (R6-224): same-pitch overlapping notes are no longer dropped but moved to overflow lane tracks
// ("<track>_overlap", after all original tracks). The roundtrip helper folds the lanes back and compares every note
// (lossless projection); the rich fixture's expected plan gains LEAD_overlap and its report lists mgl.decompile.overlap
// as a note. Expected outputs of inputs without overlaps are unchanged. Also run as ctest mgl.decompile.
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
QString fixture(const QString& rel) { return QStringLiteral(MG_FIXTURE_DIR) + "/mgl/" + rel; }
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
Composition rich() {
    auto j = Json::parse(readFile(fixture("decompile/rich_composition.json")));
    if (!j.ok()) qFatal("fixture json");
    auto c = compositionFromJson(j.value());
    if (!c.ok()) qFatal("fixture composition: %s", c.error().message.c_str());
    return c.value();
}
const mgl::Diagnostic* find(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds)
        if (d.code == code) return &d;
    return nullptr;
}
// Decompiles, checks the plan is valid and canonical, compiles it and compares the supported events.
mgl::DecompileResult roundtrip(const Composition& c, const std::string& what) {
    auto r = mgl::decompile(c);
    if (!r.ok()) { QTest::qFail(("decompile failed: " + what + "\n" + describe(r.diagnostics)).c_str(), __FILE__, __LINE__); return r; }
    const auto sem = mgl::validateSemantics(*r.document);
    if (!sem.ok()) { QTest::qFail(("invalid plan: " + what + "\n" + describe(sem.diagnostics)).c_str(), __FILE__, __LINE__); return r; }
    auto text = mgl::formatText(*r.document);
    if (!text.ok()) { QTest::qFail(("format failed: " + what + "\n" + describe(text.diagnostics)).c_str(), __FILE__, __LINE__); return r; }
    auto back = mgl::parseText(*text.text);
    if (!back.ok() || !mgl::sameAst(*back.document, *r.document)) { QTest::qFail(("canonical text does not parse back: " + what).c_str(), __FILE__, __LINE__); return r; }
    auto compiled = mgl::compile(*r.document);
    if (!compiled.ok()) { QTest::qFail(("compile failed: " + what + "\n" + describe(compiled.diagnostics)).c_str(), __FILE__, __LINE__); return r; }
    if (compiled.composition->tracks.size() != c.tracks.size() + r.overflowLanes.size()) QTest::qFail("track count differs (originals + lanes)", __FILE__, __LINE__);
    for (std::size_t i = 0; i < compiled.composition->tracks.size() && i < r.trackNames.size(); ++i)
        if (compiled.composition->tracks[i].name != r.trackNames[i]) QTest::qFail("track name map differs", __FILE__, __LINE__);
    Composition out = mgl::foldOverflowLanes(*compiled.composition, r);  // MG-665
    std::erase_if(out.sections, [&](const Section& s) { return std::find(r.fillerSections.begin(), r.fillerSections.end(), s.label) != r.fillerSections.end(); });
    const mgl::RoundtripOptions lossless{true};
    const auto want = mgl::roundtripProjection(c, lossless), got = mgl::roundtripProjection(out, lossless);
    if (!(want == got)) QTest::qFail(("roundtrip differs: " + what + "\nwant:\n" + want.describe() + "\ngot:\n" + got.describe()).c_str(), __FILE__, __LINE__);
    if (out.tracks.size() != c.tracks.size()) QTest::qFail("folded track count differs", __FILE__, __LINE__);
    return r;
}
}  // namespace

class TestMglDecompiler : public QObject {
    Q_OBJECT
private slots:
    void richPlanText();
    void richReport();
    void richRoundtrip();
    void generatedSongsRoundtrip();
    void compileFixturesRoundtrip();
    void midiRoundtrip();
    void malformedMidi();
    void importWarningsForwarded();
    void unrepresentableValues();
    void names();
    void emptyComposition();
    void chordEdgeCases();
    void overlappingSections();
    void randomCompositionsProperty();
};

void TestMglDecompiler::richPlanText() {
    auto r = mgl::decompile(rich());
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    auto text = mgl::formatText(*r.document);
    QVERIFY2(text.ok(), describe(text.diagnostics).c_str());
    const std::string want = readFile(fixture("decompile/rich_composition.expected.mgl"));
    QVERIFY2(*text.text == want, ("got:\n" + *text.text + "\nwant:\n" + want).c_str());
    QVERIFY(r.trackNames == (std::vector<std::string>{"LEAD", "bass_", "TRACK_"}));
    QVERIFY(r.sectionNames == (std::vector<std::string>{"intro_part", "B"}));
    QVERIFY(r.fillerSections == (std::vector<std::string>{"GAP_1", "TAIL"}));
    QVERIFY(r.overflowLanes == (std::vector<mgl::OverflowLane>{{"LEAD_overlap", 0}}));  // MG-665
}

void TestMglDecompiler::richReport() {
    auto r = mgl::decompile(rich());
    QVERIFY(r.ok());
    auto j = Json::parse(readFile(fixture("decompile/expected_report.json")));
    QVERIFY(j.ok());
    for (const auto& e : j.value()["diagnostics"].asArray()) {
        const std::string code = e["code"].asString();
        const auto* d = find(r.diagnostics, code);
        QVERIFY2(d, (code + " missing\n" + describe(r.diagnostics)).c_str());
        QCOMPARE(mgl::severityName(d->severity), e["severity"].asString());
        QVERIFY2(d->message.rfind(std::to_string(e["count"].asInt()) + " ", 0) == 0, (code + ": " + d->message).c_str());
        QCOMPARE(d->path, e["path"].asString());
        int n = 0;
        for (const auto& x : r.diagnostics) n += x.code == code;
        QVERIFY2(n == 1, (code + " reported more than once").c_str());
    }
    for (const auto& code : j.value()["absent"].asArray()) QVERIFY2(!find(r.diagnostics, code.asString()), code.asString().c_str());
    QVERIFY(!mgl::hasErrors(r.diagnostics));
}

void TestMglDecompiler::richRoundtrip() {
    const Composition c = rich();
    roundtrip(c, "rich fixture");
    // the projection itself follows the documented rules: 6 notes on LEAD (overlap dropped), CC + one bend
    const auto p = mgl::roundtripProjection(c);
    QCOMPARE(p.tracks[0].notes.size(), std::size_t(6));
    QCOMPARE(mgl::roundtripProjection(c, mgl::RoundtripOptions{true}).tracks[0].notes.size(), std::size_t(7));  // MG-665: lossless keeps it
    QCOMPARE(p.tracks[0].controls.size(), std::size_t(2));
    QCOMPARE(p.tracks[0].controls[1].b, 2000);
    QCOMPARE(p.chords.size(), std::size_t(5));  // the two-bar C chord is cut at the bar line
}

void TestMglDecompiler::generatedSongsRoundtrip() {
    const auto& presets = gen::genrePresets();
    QVERIFY(presets.size() >= 3);
    for (std::size_t i = 0; i < 3; ++i) {
        gen::ComposeRequest req;
        req.preset = presets[i].id;
        req.seed = 5 + i;
        auto song = gen::composeSong(req);
        QVERIFY2(song.ok(), song.ok() ? "" : song.error().message.c_str());
        QElapsedTimer t;
        t.start();
        roundtrip(song.value(), "preset " + req.preset);
        qInfo("preset %s: %d bars, decompile+compile+checks %lld ms", req.preset.c_str(), song.value().totalBars(), static_cast<long long>(t.elapsed()));
        QVERIFY2(t.elapsed() < 5000, "bounded roundtrip time (Debug; measured about 1.1 s for 160 bars)");
    }
}

void TestMglDecompiler::compileFixturesRoundtrip() {
    for (const QString& rel : {QStringLiteral("compile/exact.mgl"), QStringLiteral("compile/reference.mgl"), QStringLiteral("arrangement/five_minute.mgl")}) {
        auto p = mgl::parseAny(readFile(fixture(rel)));
        QVERIFY(p.ok());
        mgl::CompileOptions o;
        o.seed = 4;
        auto c = mgl::compile(*p.document, o);
        QVERIFY2(c.ok(), describe(c.diagnostics).c_str());
        roundtrip(*c.composition, rel.toStdString());
    }
}

void TestMglDecompiler::midiRoundtrip() {
    gen::ComposeRequest req;
    req.seed = 11;
    auto song = gen::composeSong(req);
    QVERIFY(song.ok());
    const auto bytes = midi::writeSmf(midi::compositionToSmf(song.value()));
    auto smf = midi::readSmf(bytes);
    QVERIFY(smf.ok());
    midi::ImportReport rep;
    auto imported = midi::smfToComposition(smf.value(), rep);
    QVERIFY(imported.ok());
    auto r = mgl::decompileMidi(bytes);
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    auto direct = mgl::decompile(imported.value());
    QVERIFY(direct.ok());
    QCOMPARE(mgl::dumpCanonical(*r.document), mgl::dumpCanonical(*direct.document));
    roundtrip(imported.value(), "imported MIDI");
}

void TestMglDecompiler::malformedMidi() {
    const std::vector<std::vector<std::uint8_t>> inputs = {{}, {'M', 'T', 'h', 'd', 0, 0, 0}, std::vector<std::uint8_t>(64, 0xFF)};
    for (const auto& bytes : inputs) {
        auto r = mgl::decompileMidi(bytes);
        QVERIFY(!r.ok());
        QVERIFY2(find(r.diagnostics, "mgl.decompile.midi"), describe(r.diagnostics).c_str());
    }
}

void TestMglDecompiler::importWarningsForwarded() {
    // Format 0, one track, 96 PPQ: a note-off without a note-on, then end of track (hand-built bytes).
    const std::vector<std::uint8_t> bytes = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96,
                                             'M', 'T', 'r', 'k', 0, 0, 0, 8, 0x00, 0x80, 0x3C, 0x00, 0x00, 0xFF, 0x2F, 0x00};
    auto r = mgl::decompileMidi(bytes);
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    QVERIFY2(find(r.diagnostics, "mgl.decompile.import"), describe(r.diagnostics).c_str());
    QCOMPARE(*r.document->ppq, 96);
}

void TestMglDecompiler::unrepresentableValues() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "A";
    t.channel = 20;  // beyond MIDI channels
    Note silent;
    silent.id = c.allocateId();
    silent.duration = 480;
    silent.velocity = 0;  // not a sounding note
    t.notes.push_back(silent);
    c.tracks.push_back(t);
    auto r = mgl::decompile(c);
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    const auto* d = find(r.diagnostics, "mgl.decompile.unrepresentable");
    QVERIFY2(d, describe(r.diagnostics).c_str());
    QVERIFY2(d->message.rfind("2 ", 0) == 0, d->message.c_str());
    QCOMPARE(d->path, std::string("/tracks/0/channel"));
    QVERIFY(r.document->patches.empty());
}

void TestMglDecompiler::names() {
    Composition c;
    c.sections.push_back(Section{"1st verse", "verse", 0, 1, 0.5, 0.5, false});
    c.sections.push_back(Section{"SECTION", "", 1, 1, 0.5, 0.5, false});
    const std::vector<std::string> trackNames = {"", "9lives", "a b", "TRACK", "x", "x", std::string(80, 'z')};
    for (const auto& n : trackNames) {
        Track t;
        t.id = c.allocateId();
        t.name = n;
        t.role = TrackRole::Lead;
        t.channel = static_cast<int>(c.tracks.size());
        c.tracks.push_back(t);
    }
    auto r = roundtrip(c, "names");
    QVERIFY(r.ok());
    std::set<std::string> unique(r.trackNames.begin(), r.trackNames.end());
    QCOMPARE(unique.size(), r.trackNames.size());
    for (const auto& n : r.trackNames) QVERIFY2(mgl::isIdentifier(n) && !mgl::isKeyword(n), n.c_str());
    for (const auto& n : r.sectionNames) QVERIFY2(mgl::isIdentifier(n) && !mgl::isKeyword(n), n.c_str());
    QCOMPARE(r.trackNames[4], std::string("x"));
    QCOMPARE(r.trackNames[5], std::string("x_2"));
    QVERIFY(find(r.diagnostics, "mgl.decompile.rename"));
}

void TestMglDecompiler::emptyComposition() {
    Composition c;
    c.title = "Empty";
    auto r = roundtrip(c, "empty");
    QVERIFY(r.ok());
    QCOMPARE(r.document->sections.size(), std::size_t(1));
    QCOMPARE(r.document->sections[0].name, std::string("ALL"));
    QCOMPARE(r.document->sections[0].bars, 1);
    QVERIFY(r.document->patches.empty());
}

void TestMglDecompiler::chordEdgeCases() {
    auto base = [] {
        Composition c;
        c.sections.push_back(Section{"A", "verse", 0, 2, 0.5, 0.5, false});
        return c;
    };
    auto chord = [](Tick s, Tick d, const std::string& sym, int root, std::vector<int> pcs) {
        ChordEvent e;
        e.start = s;
        e.duration = d;
        e.symbol = sym;
        e.root = root;
        e.pitchClasses = std::move(pcs);
        return e;
    };
    {  // off the bar line
        Composition c = base();
        c.chords = {chord(100, 1820, "C", 0, {0, 4, 7}), chord(1920, 1920, "G", 7, {7, 11, 2})};
        auto r = mgl::decompile(c);
        QVERIFY(r.ok() && find(r.diagnostics, "mgl.decompile.chord") && r.document->harmonies.empty());
    }
    {  // symbol outside the MGL grammar
        Composition c = base();
        c.chords = {chord(0, 3840, "H7?", 0, {0})};
        auto r = mgl::decompile(c);
        QVERIFY(r.ok() && find(r.diagnostics, "mgl.decompile.chord") && r.document->harmonies.empty());
    }
    {  // a bar without chord inside a section with chords
        Composition c = base();
        c.chords = {chord(0, 1920, "C", 0, {0, 4, 7})};
        auto r = mgl::decompile(c);
        QVERIFY(r.ok() && find(r.diagnostics, "mgl.decompile.chord") && r.document->harmonies.empty());
    }
    {  // three chords in a 4/4 bar at PPQ 480 (640 ticks each) roundtrip
        Composition c = base();
        c.chords = {chord(0, 640, "C", 0, {0, 4, 7}), chord(640, 640, "F", 5, {5, 9, 0}), chord(1280, 640, "G", 7, {7, 11, 2}),
                    chord(1920, 1920, "C", 0, {0, 4, 7})};
        auto r = roundtrip(c, "three chords per bar");
        QVERIFY(!find(r.diagnostics, "mgl.decompile.chord"));
    }
}

void TestMglDecompiler::overlappingSections() {
    Composition c;
    c.sections.push_back(Section{"A", "verse", 0, 4, 0.5, 0.5, false});
    c.sections.push_back(Section{"B", "chorus", 2, 4, 0.5, 0.5, false});
    auto r = mgl::decompile(c);
    QVERIFY(r.ok());
    QVERIFY(find(r.diagnostics, "mgl.decompile.sections"));
    QCOMPARE(r.document->sections.size(), std::size_t(1));
    QCOMPARE(r.document->sections[0].name, std::string("ALL"));
    QCOMPARE(r.document->sections[0].bars, 6);
}

void TestMglDecompiler::randomCompositionsProperty() {
    std::mt19937 rng(1580);
    QElapsedTimer timer;
    timer.start();
    for (int iter = 0; iter < 60; ++iter) {
        const int ppqs[] = {96, 480, 960};
        Composition c;
        c.title = "random " + std::to_string(iter);
        c.timeMap = TimeMap(ppqs[rng() % 3]);
        c.timeMap.setTempo(0, 60 + static_cast<double>(rng() % 120));
        if (rng() % 2) c.timeMap.setMeter(0, 3, 4);
        if (rng() % 2) c.timeMap.setMeter(2, 7, 8);
        const int bars = 4 + static_cast<int>(rng() % 4);
        if (rng() % 2) c.timeMap.setTempo(c.timeMap.barToTick(1) + static_cast<Tick>(rng() % 100), 90 + static_cast<double>(rng() % 60));
        if (rng() % 3) {
            c.sections.push_back(Section{"S1", "verse", 0, 2, 0.4, 0.3, false});
            c.sections.push_back(Section{"S2", "chorus", 2 + static_cast<int>(rng() % 2), 2, 0.9, 0.7, false});
        }
        const Tick end = c.timeMap.barToTick(bars);
        const int ntracks = 1 + static_cast<int>(rng() % 3);
        for (int k = 0; k < ntracks; ++k) {
            Track t;
            t.id = c.allocateId();
            t.name = "T" + std::to_string(k);
            t.role = k == 0 ? TrackRole::Lead : TrackRole::Pad;
            t.channel = k;
            t.program = static_cast<int>(rng() % 128);
            const int nn = static_cast<int>(rng() % 40);
            for (int q = 0; q < nn; ++q) {
                Note n;
                n.id = c.allocateId();
                n.start = static_cast<Tick>(rng() % static_cast<unsigned>(end - 1));
                n.duration = 1 + static_cast<Tick>(rng() % static_cast<unsigned>(std::min<Tick>(end - n.start, 2000)));
                n.pitch = static_cast<int>(rng() % 128);
                n.velocity = 1 + static_cast<int>(rng() % 127);
                n.articulation = static_cast<Articulation>(rng() % 6);
                t.notes.push_back(n);
            }
            const int nc = static_cast<int>(rng() % 10);
            for (int q = 0; q < nc; ++q) {
                ControlEvent e;
                e.tick = static_cast<Tick>(rng() % static_cast<unsigned>(end));
                const int kind = static_cast<int>(rng() % 3);
                if (kind == 0) { e.type = ControlType::ControlChange; e.a = static_cast<int>(rng() % 128); e.b = static_cast<int>(rng() % 128); }
                else if (kind == 1) { e.type = ControlType::PitchBend; e.b = static_cast<int>(rng() % 16384) - 8192; }
                else { e.type = ControlType::ChannelPressure; e.a = static_cast<int>(rng() % 128); }
                t.controls.push_back(e);
            }
            t.sortEvents();
            c.tracks.push_back(t);
        }
        roundtrip(c, c.title);
        if (QTest::currentTestFailed()) return;
    }
    qInfo("60 random compositions roundtripped in %lld ms", static_cast<long long>(timer.elapsed()));
}

MG_QTEST_GUILESS_MAIN(test_mgl_decompiler, TestMglDecompiler)
#include "test_mgl_decompiler.moc"
