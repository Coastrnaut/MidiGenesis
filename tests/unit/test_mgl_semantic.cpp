// MG-150 MGL semantic validation: unknown references (with suggestions), registered engines and parameter
// contracts, ranges, contradictions, cycles and dependency order. Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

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
const Diagnostic* find(const std::vector<Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds) if (d.code == code) return &d;
    return nullptr;
}
}  // namespace

class TestMglSemantic : public QObject {
    Q_OBJECT
private slots:
    // US1
    void validFixturesHaveNoErrors();
    void manifestCases();
    void suggestionsAreActionable();
    void injectedRegistryAndDisabledEngine();
    void locationsAndPaths();
    // US2
    void paramContractsFromRegistry();
    void roleChecks();
    void pitchToMidiTable();
    void keyResolution();
    // US3
    void cyclesReportedOnceWithPath();
    void dependencyOrder();
    void longChainsAreBounded();
};

void TestMglSemantic::validFixturesHaveNoErrors() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    QVERIFY(reg.contains("bass_octave"));
    QVERIFY(reg.contains("contour_arch"));
    for (const char* f : {"valid/reference_plan.json", "valid/time_and_groups.json", "valid/minimal.json"}) {
        auto doc = loadJson(readFile(fixture(f)));
        QVERIFY2(doc.ok(), f);
        auto r = validateSemantics(*doc.document);
        QVERIFY2(r.ok(), qPrintable(QString(f) + "\n" + QString::fromStdString(describe(r.diagnostics))));
    }
    auto text = parseText(readFile(fixture("text/reference_plan.mgl")));
    QVERIFY(text.ok());
    auto r = validateSemantics(*text.document);
    QVERIFY2(r.diagnostics.empty(), describe(r.diagnostics).c_str());
    QCOMPARE(r.symbols.tracks.at("LEAD"), std::size_t(1));
    QCOMPARE(r.symbols.harmonies.at("main"), std::size_t(0));
}

void TestMglSemantic::manifestCases() {
    auto manifest = Json::parse(readFile(fixture("semantic/cases.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 30);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        const Document doc = parseOk(c["input"].asString());
        auto r = validateSemantics(doc);
        std::vector<std::string> got, want;
        for (const auto& d : r.diagnostics) got.push_back(d.code + "@" + d.path);
        for (const auto& e : c["expect"].asArray()) want.push_back(e.asString());
        std::sort(got.begin(), got.end());
        std::sort(want.begin(), want.end());
        QVERIFY2(got == want, qPrintable(QString::fromStdString(name + ":\n" + describe(r.diagnostics))));
        QCOMPARE(r.ok(), want.empty());
        for (const auto& d : r.diagnostics) QVERIFY2(!d.message.empty(), name.c_str());
    }
}

void TestMglSemantic::suggestionsAreActionable() {
    auto r = validateSemantics(parseOk("THEME MAIN { MOTIF D4 }\nTRACK LEAD { THEME MIAN; ENGINE bass_octav }"));
    const Diagnostic* ref = find(r.diagnostics, "mgl.sem.unknown_reference");
    QVERIFY(ref && ref->hint.find("MAIN") != std::string::npos);
    const Diagnostic* eng = find(r.diagnostics, "mgl.sem.unknown_engine");
    QVERIFY(eng && eng->hint.find("bass_octave") != std::string::npos);
    auto p = validateSemantics(parseOk("TRACK T { ENGINE bass_octave; PARAM zz = 1 }"));
    const Diagnostic* par = find(p.diagnostics, "mgl.sem.unknown_param");
    QVERIFY(par && !par->hint.empty());
    QCOMPARE(nearestName("MIAN", {"MAIN", "BASS"}).value(), std::string("MAIN"));
    QCOMPARE(nearestName("lead", {"LEAD"}).value(), std::string("LEAD"));
    QVERIFY(!nearestName("completely_different", {"MAIN"}).has_value());
    QCOMPARE(nearestName("ab", {"ac", "aa"}).value(), std::string("aa"));  // tie -> lexicographically first
}

void TestMglSemantic::injectedRegistryAndDisabledEngine() {
    gen::GeneratorRegistry reg = gen::GeneratorRegistry::builtin();
    QVERIFY(reg.setEnabled("bass_octave", false).ok());
    SemanticOptions opt;
    opt.registry = &reg;
    auto r = validateSemantics(parseOk("TRACK T { ENGINE bass_octave }"), opt);
    QVERIFY(!r.ok());
    QVERIFY(find(r.diagnostics, "mgl.sem.engine_disabled"));
    gen::GeneratorRegistry empty;
    opt.registry = &empty;
    QVERIFY(find(validateSemantics(parseOk("TRACK T { ENGINE contour_arch }"), opt).diagnostics, "mgl.sem.unknown_engine"));
}

void TestMglSemantic::locationsAndPaths() {
    auto text = validateSemantics(parseOk("\nTRACK T {\n  THEME NOPE\n}"));
    QCOMPARE(text.diagnostics.size(), std::size_t(1));
    QCOMPARE(text.diagnostics[0].path, std::string("/tracks/0/theme"));
    QCOMPARE(text.diagnostics[0].location.line, 4);  // MG-881: the THEME token line (MGL header is line 1)
    QCOMPARE(text.diagnostics[0].location.column, 9);  // the theme name NOPE
    auto json = loadJson(R"({"mgl_version":1,"tracks":[{"name":"T","theme":"NOPE"}]})");
    QVERIFY(json.ok());
    auto r = validateSemantics(*json.document);
    QCOMPARE(r.diagnostics.size(), std::size_t(1));
    QCOMPARE(r.diagnostics[0].path, std::string("/tracks/0/theme"));
    QVERIFY(!r.diagnostics[0].location.known());
}

void TestMglSemantic::paramContractsFromRegistry() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    const gen::StrategyInfo* withParams = nullptr;
    const auto all = reg.list();
    for (const auto& s : all) if (!s.params.empty()) { withParams = &s; break; }
    QVERIFY(withParams != nullptr);
    const gen::ParamSpec& p = withParams->params.front();
    auto plan = [&](double v) {
        Document d;
        TrackStmt t;
        t.name = "T";
        t.engine = withParams->id;
        t.params[p.name] = v;
        d.tracks.push_back(t);
        return validateSemantics(d);
    };
    QVERIFY2(plan(p.min).ok(), describe(plan(p.min).diagnostics).c_str());
    QVERIFY(plan(p.max).ok());
    QVERIFY(plan(p.def).ok());
    const double span = std::max(1.0, p.max - p.min);
    QVERIFY(find(plan(p.max + span).diagnostics, "mgl.sem.param_range"));
    QVERIFY(find(plan(p.min - span).diagnostics, "mgl.sem.param_range"));
}

void TestMglSemantic::roleChecks() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    auto info = reg.info("bass_octave");
    QVERIFY(info.ok());
    QVERIFY(!info.value().roles.empty());
    // A role the engine does not offer is a warning, not an error.
    std::string other;
    for (const char* candidate : {"drums", "pad", "lead", "percussion"}) {
        auto role = roleFromName(candidate);
        if (role.ok() && std::find(info.value().roles.begin(), info.value().roles.end(), role.value()) == info.value().roles.end()) { other = candidate; break; }
    }
    QVERIFY(!other.empty());
    auto r = validateSemantics(parseOk("TRACK T { ENGINE bass_octave; ROLE " + other + " }"));
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    const Diagnostic* w = find(r.diagnostics, "mgl.sem.role_mismatch");
    QVERIFY(w && w->severity == Severity::Warning);
    QVERIFY(validateSemantics(parseOk("TRACK T { ENGINE bass_octave; ROLE bass }")).diagnostics.empty());
}

void TestMglSemantic::pitchToMidiTable() {
    struct Case { const char* name; int midi; };
    for (const Case& c : {Case{"C4", 60}, Case{"A4", 69}, Case{"B#3", 60}, Case{"Cb4", 59}, Case{"G9", 127}, Case{"C-1", 0},
                          Case{"F##2", 43}, Case{"Ebb5", 74}, Case{"D2", 38}}) {
        auto m = pitchToMidi(c.name);
        QVERIFY2(m.ok(), c.name);
        QCOMPARE(m.value(), c.midi);
    }
    for (const char* bad : {"G#9", "Cb-1", "A9", "H4", "", "C"}) QVERIFY2(!pitchToMidi(bad).ok(), bad);
}

void TestMglSemantic::keyResolution() {
    QVERIFY(validateSemantics(parseOk("KEY F#_DORIAN")).ok());
    QVERIFY(validateSemantics(parseOk("KEY Bb_HARMONIC_MINOR")).ok());
    Document d;
    d.key = KeySpec{"X", "minor", {}};  // programmatic document bypassing the loader
    auto r = validateSemantics(d);
    QVERIFY(find(r.diagnostics, "mgl.sem.unknown_pitch_class"));
}

void TestMglSemantic::cyclesReportedOnceWithPath() {
    auto r3 = validateSemantics(parseOk("TRACK A { FOLLOW TRACK B }\nTRACK B { FOLLOW TRACK C }\nTRACK C { FOLLOW TRACK A }\nTRACK D { FOLLOW TRACK A }"));
    QCOMPARE(countCode(r3.diagnostics, "mgl.sem.cycle"), std::size_t(1));
    QVERIFY2(find(r3.diagnostics, "mgl.sem.cycle")->message.find("A -> B -> C -> A") != std::string::npos,
             find(r3.diagnostics, "mgl.sem.cycle")->message.c_str());
    QCOMPARE(r3.diagnostics.size(), std::size_t(1));  // D follows into the cycle but is not itself cyclic
    auto r2 = validateSemantics(parseOk("TRACK A { FOLLOW TRACK B }\nTRACK B { FOLLOW TRACK A }"));
    QCOMPARE(countCode(r2.diagnostics, "mgl.sem.cycle"), std::size_t(1));
    auto self = validateSemantics(parseOk("THEME X FROM X { MOTIF C4 }"));
    QCOMPARE(countCode(self.diagnostics, "mgl.sem.cycle"), std::size_t(1));
    QVERIFY(find(self.diagnostics, "mgl.sem.cycle")->message.find("X -> X") != std::string::npos);
    auto themes = validateSemantics(parseOk("THEME P FROM Q { MOTIF C4 }\nTHEME Q FROM R { MOTIF C4 }\nTHEME R FROM P { MOTIF C4 }"));
    QCOMPARE(countCode(themes.diagnostics, "mgl.sem.cycle"), std::size_t(1));
}

void TestMglSemantic::dependencyOrder() {
    auto r = validateSemantics(parseOk("HARMONY { C }\nTRACK LEAD { FOLLOW TRACK BASS }\nTRACK PAD { }\nTRACK BASS { FOLLOW HARMONY }\nTRACK ECHO { FOLLOW TRACK LEAD }\n"
                                       "THEME V FROM M { MOTIF C4 }\nTHEME M { MOTIF D4 }"));
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    const auto& order = r.symbols.trackOrder;
    QCOMPARE(order.size(), std::size_t(4));
    auto pos = [&](std::size_t idx) { return std::find(order.begin(), order.end(), idx) - order.begin(); };
    QVERIFY(pos(2) < pos(0));  // BASS before LEAD
    QVERIFY(pos(0) < pos(3));  // LEAD before ECHO
    QCOMPARE(r.symbols.themeOrder, (std::vector<std::size_t>{1, 0}));
    auto cyc = validateSemantics(parseOk("TRACK A { FOLLOW TRACK B }\nTRACK B { FOLLOW TRACK A }\nTRACK C { }"));
    QCOMPARE(cyc.symbols.trackOrder, std::vector<std::size_t>{2});
}

void TestMglSemantic::longChainsAreBounded() {
    Document chain, cycle;
    for (int i = 0; i < 1000; ++i) {
        TrackStmt t;
        t.name = "T" + std::to_string(i);
        if (i > 0) t.follow = FollowSpec{FollowKind::Track, "T" + std::to_string(i - 1)};
        chain.tracks.push_back(t);
        TrackStmt c;
        c.name = "C" + std::to_string(i);
        c.follow = FollowSpec{FollowKind::Track, "C" + std::to_string((i + 1) % 1000)};
        cycle.tracks.push_back(c);
    }
    QElapsedTimer timer;
    timer.start();
    auto a = validateSemantics(chain);
    QVERIFY(timer.elapsed() < 1000);
    QVERIFY(a.ok());
    QCOMPARE(a.symbols.trackOrder.size(), std::size_t(1000));
    QCOMPARE(a.symbols.trackOrder.front(), std::size_t(0));
    timer.restart();
    auto b = validateSemantics(cycle);
    QVERIFY(timer.elapsed() < 1000);
    QCOMPARE(countCode(b.diagnostics, "mgl.sem.cycle"), std::size_t(1));
    QVERIFY(b.symbols.trackOrder.empty());
}

MG_QTEST_GUILESS_MAIN(test_mgl_semantic, TestMglSemantic)
#include "test_mgl_semantic.moc"
