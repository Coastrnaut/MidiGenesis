// MG-147 MGL design contract: versioned JSON AST, strict schema fixtures, canonical dump, single score model.
// Written before the implementation (red phase recorded in .autonomy/evidence/MG-147/).
#include "mg_test_main.h"
#include <QtTest>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>

#include <functional>
#include <string>
#include <type_traits>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"

using namespace mg;
using namespace mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    std::string out;
    out.reserve(s.size());
    for (char c : s) if (c != '\r') out.push_back(c);  // CRLF-tolerant checkouts
    return out;
}
QString fixture(const QString& rel) { return QStringLiteral(MG_FIXTURE_DIR) + "/mgl/" + rel; }

bool hasCodeAt(const std::vector<Diagnostic>& ds, const std::string& code, const std::string& path) {
    for (const auto& d : ds) if (d.code == code && d.path == path) return true;
    return false;
}
std::string describe(const std::vector<Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += formatDiagnostic(d) + "\n";
    return s;
}
// Walk JSON and collect every object key.
void collectKeys(const Json& j, std::vector<std::string>& keys) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) { keys.push_back(k); collectKeys(v, keys); }
    } else if (j.isArray()) {
        for (const auto& v : j.asArray()) collectKeys(v, keys);
    }
}

Document fullDocument() {
    Document d;
    d.title = "Full";
    d.ppq = 480;
    d.pickup = Duration::parse("1/8").value();
    d.key = KeySpec{"Bb", "major", {}};
    d.tempos.push_back(TempoStmt{120.0, std::nullopt, {}});
    d.tempos.push_back(TempoStmt{140.0, BeatPosition{5, Rational(3, 2)}, {}});
    d.meters.push_back(MeterStmt{4, 4, std::nullopt, {}});
    d.meters.push_back(MeterStmt{6, 8, 9, {}});
    SectionStmt s; s.name = "A"; s.bars = 8; s.type = "verse"; s.energy = 0.5; s.tension = 0.2; s.harmony = "main";
    d.sections.push_back(s);
    HarmonyStmt h; h.name = "main";
    HarmonyBar b1; b1.chords = {"Bb", "Gm7"};
    HarmonyBar inner; inner.chords = {"Eb/G"};
    HarmonyBar grp; grp.group = {inner}; grp.repeat = 2;
    h.bars = {b1, grp};
    d.harmonies.push_back(h);
    ThemeStmt t; t.name = "M"; t.motif = {"Bb4", kRest, "D5"};
    t.rhythm = {Duration::parse("1/4").value(), Duration::parse("1/8t").value(), Duration::parse("1/2.").value()};
    t.development = "inversion";
    d.themes.push_back(t);
    ThemeStmt t2; t2.name = "N"; t2.from = "M";
    d.themes.push_back(t2);
    TrackStmt tr; tr.name = "LEAD"; tr.engine = "contour_arch"; tr.role = "lead";
    tr.follow = FollowSpec{FollowKind::Harmony, "main"}; tr.registerLow = "C4"; tr.registerHigh = "C6";
    tr.theme = "M"; tr.variation = 0.25; tr.params = {{"density", 0.5}}; tr.sections = {"A"}; tr.channel = 1; tr.program = 80;
    d.tracks.push_back(tr);
    return d;
}
}  // namespace

class TestMglAst : public QObject {
    Q_OBJECT
private slots:
    // ---------- US1: schema fixtures ----------
    void validFixturesLoadAndRedumpIdentically();
    void invalidFixturesReportCodeAndPath();
    void multipleErrorsInOnePassDeterministic();
    void versionCheckedFirstAndStops();
    void programmaticDocumentRoundTrips();
    void durationNotation();
    void beatAndIdentifierNotation();
    // ---------- US2: single canonical score model ----------
    void noCompetingScoreModel();
    // ---------- US3: text form fixture is present for MG-149 ----------
    void textFixturePresent();
    // ---------- US4: safety and resource bounds ----------
    void hostileIdentifiersRefused();
    void resourceLimits();
    void titleEncodingAndProgrammaticDepth();
    void diagnosticFormatting();
};

void TestMglAst::validFixturesLoadAndRedumpIdentically() {
    QDir dir(fixture("valid"));
    const auto files = dir.entryList({"*.json"}, QDir::Files, QDir::Name);
    QVERIFY(files.size() >= 3);
    for (const auto& f : files) {
        const std::string text = readFile(dir.filePath(f));
        QVERIFY2(!text.empty(), qPrintable(f));
        auto r = loadJson(text);
        QVERIFY2(r.ok(), qPrintable(f + ": " + QString::fromStdString(describe(r.diagnostics))));
        QVERIFY2(!hasErrors(r.diagnostics), qPrintable(f));
        // Independent oracle: the fixture text was produced by a separate JSON implementation.
        QCOMPARE(QString::fromStdString(dumpCanonical(*r.document)), QString::fromStdString(text));
        QVERIFY(toJson(*r.document) == Json::parse(text).value());
        // Idempotence.
        auto again = loadJson(dumpCanonical(*r.document));
        QVERIFY(again.ok());
        QVERIFY(sameAst(*again.document, *r.document));
    }
}

void TestMglAst::invalidFixturesReportCodeAndPath() {
    auto manifest = Json::parse(readFile(fixture("invalid/expected.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asObject().size() >= 18);
    for (const auto& [file, exp] : manifest.value().asObject()) {
        const std::string text = readFile(fixture("invalid/" + QString::fromStdString(file)));
        QVERIFY2(!text.empty(), file.c_str());
        auto r = loadJson(text);
        QVERIFY2(!r.ok(), file.c_str());
        QVERIFY2(hasErrors(r.diagnostics), file.c_str());
        const std::string code = exp["code"].asString();
        const std::string path = exp["path"].asString();
        QVERIFY2(hasCodeAt(r.diagnostics, code, path),
                 qPrintable(QString::fromStdString(file + " expected " + code + " at '" + path + "', got:\n" + describe(r.diagnostics))));
        for (const auto& d : r.diagnostics) QVERIFY(!d.message.empty());
    }
}

void TestMglAst::multipleErrorsInOnePassDeterministic() {
    const std::string text = R"({"mgl_version":1,"ppq":"x","title":null,"bogus":1,
        "sections":[{"name":"1bad","bars":"4"}],"tracks":[{"name":"T","channel":1.5,"register":{"low":"Q9","high":"C4"}}]})";
    auto a = loadJson(text);
    auto b = loadJson(text);
    QVERIFY(!a.ok());
    QVERIFY2(a.diagnostics.size() >= 6, describe(a.diagnostics).c_str());
    QCOMPARE(a.diagnostics.size(), b.diagnostics.size());
    for (std::size_t i = 0; i < a.diagnostics.size(); ++i) {
        QCOMPARE(a.diagnostics[i].code, b.diagnostics[i].code);
        QCOMPARE(a.diagnostics[i].path, b.diagnostics[i].path);
    }
    QVERIFY(hasCodeAt(a.diagnostics, "mgl.schema.type", "/ppq"));
    QVERIFY(hasCodeAt(a.diagnostics, "mgl.schema.null_value", "/title"));
    QVERIFY(hasCodeAt(a.diagnostics, "mgl.schema.unknown_field", "/bogus"));
    QVERIFY(hasCodeAt(a.diagnostics, "mgl.schema.identifier", "/sections/0/name"));
    QVERIFY(hasCodeAt(a.diagnostics, "mgl.schema.type", "/tracks/0/channel"));
    QVERIFY(hasCodeAt(a.diagnostics, "mgl.schema.pitch", "/tracks/0/register/low"));
}

void TestMglAst::versionCheckedFirstAndStops() {
    auto r = loadJson(R"({"mgl_version":99,"bogus":true})");
    QVERIFY(!r.ok());
    QCOMPARE(r.diagnostics.size(), std::size_t(1));
    QCOMPARE(r.diagnostics[0].code, std::string("mgl.schema.unsupported_version"));
    QVERIFY(!loadJson("").ok());
    QCOMPARE(loadJson("").diagnostics[0].code, std::string("mgl.schema.json_parse"));
    QCOMPARE(loadJson("{\"mgl_version\":0}").diagnostics[0].code, std::string("mgl.schema.unsupported_version"));
}

void TestMglAst::programmaticDocumentRoundTrips() {
    const Document d = fullDocument();
    const std::string text = dumpCanonical(d);
    auto r = loadJson(text);
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    QVERIFY(sameAst(*r.document, d));
    QCOMPARE(QString::fromStdString(dumpCanonical(*r.document)), QString::fromStdString(text));
    // Optional fields omitted when unset.
    auto j = toJson(Document{});
    QCOMPARE(j.asObject().size(), std::size_t(1));
    QCOMPARE(j["mgl_version"].asInt(), std::int64_t(1));
    // Enumerations are lowercase in JSON.
    auto full = toJson(d);
    QCOMPARE(full["tracks"].asArray()[0]["follow"]["kind"].asString(), std::string("harmony"));
}

void TestMglAst::durationNotation() {
    struct Case { const char* in; const char* canon; std::int64_t vn; std::int64_t vd; };
    const Case cases[] = {
        {"1/4", "1/4", 1, 4}, {"2/8", "1/4", 1, 4}, {"3/8", "3/8", 3, 8}, {"1/4.", "1/4.", 3, 8},
        {"1/4..", "1/4..", 7, 16}, {"1/8t", "1/8t3:2", 1, 12}, {"1/8t3:2", "1/8t3:2", 1, 12},
        {"1/16t5", "1/16t5:4", 1, 20}, {"1/8t7", "1/8t7:4", 1, 14}, {"1/4t6", "1/4t6:4", 1, 6}, {"1/1", "1/1", 1, 1},
        {"1/2.t3:2", "1/2.t3:2", 1, 2},
    };
    for (const auto& c : cases) {
        auto d = Duration::parse(c.in);
        QVERIFY2(d.ok(), c.in);
        QCOMPARE(QString::fromStdString(d.value().toString()), QString(c.canon));
        QVERIFY2(d.value().value() == Rational(c.vn, c.vd), c.in);
        QVERIFY(Duration::parse(d.value().toString()).value() == d.value());
    }
    for (const char* bad : {"", "1", "0/4", "1/0", "-1/4", "1/4...", "1/4t0", "1/4t1", "1/4t3:0", "a/4", "1/ 4",
                            "1/4x", "99999999999/1", "1/65537", "1/4t3:2:1", "1//4", "1/4t:2", "1/3"}) {
        QVERIFY2(!Duration::parse(bad).ok(), bad);
    }
}

void TestMglAst::beatAndIdentifierNotation() {
    QVERIFY(parseBeat("1").value() == Rational(1));
    QVERIFY(parseBeat("5/2").value() == Rational(5, 2));
    QVERIFY(parseBeat("10/4").value() == Rational(5, 2));
    QCOMPARE(beatToString(Rational(5, 2)), std::string("5/2"));
    QCOMPARE(beatToString(Rational(3)), std::string("3"));
    for (const char* bad : {"", "0", "-1", "1/0", "x", "1.5", "0/3"}) QVERIFY2(!parseBeat(bad).ok(), bad);

    for (const char* ok : {"A", "_x", "bass_octave", "MAIN2"}) QVERIFY2(isIdentifier(ok), ok);
    for (const char* bad : {"", "1a", "a-b", "a.b", "../x", "C:\\x", "http://x", "$(cmd)", "a b", "x;y", "\xC3\xA9"})
        QVERIFY2(!isIdentifier(bad), bad);
    QVERIFY(isIdentifier(std::string(64, 'a')));
    QVERIFY(!isIdentifier(std::string(65, 'a')));
    QVERIFY(isEnumWord("retrograde_inversion"));
    QVERIFY(!isEnumWord("Sequential"));

    for (const char* ok : {"C4", "F#4", "Bb-1", "G##9", "Abb0", "B9"}) QVERIFY2(isPitchName(ok), ok);
    for (const char* bad : {"H4", "C", "C10", "C#b4", "c4", "C-2", "Cx4"}) QVERIFY2(!isPitchName(bad), bad);
    for (const char* ok : {"Dm", "Bb", "C/E", "G7b9", "F#m7", "Cmaj7", "Bbsus4", "C7(#11)", "Ab/Eb"}) QVERIFY2(isChordSymbol(ok), ok);
    for (const char* bad : {"", "X7", "dm", "C/H", "C/", "C D", "C;rm"}) QVERIFY2(!isChordSymbol(bad), bad);
    QVERIFY(isPitchClassName("F#"));
    QVERIFY(!isPitchClassName("F#4"));
}

void TestMglAst::noCompetingScoreModel() {
    static_assert(std::is_same_v<decltype(BeatPosition{}.beat), Rational>);
    static_assert(std::is_same_v<decltype(Duration{}.value()), Rational>);
    std::vector<std::string> keys;
    collectKeys(toJson(fullDocument()), keys);
    QVERIFY(keys.size() > 30);
    for (const auto& k : keys) {
        QVERIFY2(k != "notes" && k != "controls" && k != "events" && k != "velocity" && k != "ticks", k.c_str());
    }
    // An attempt to smuggle note events is a closed-schema error.
    auto r = loadJson(R"({"mgl_version":1,"tracks":[{"name":"A","notes":[{"pitch":60}]}]})");
    QVERIFY(!r.ok());
    QVERIFY(hasCodeAt(r.diagnostics, "mgl.schema.unknown_field", "/tracks/0/notes"));
}

void TestMglAst::textFixturePresent() {
    const std::string text = readFile(fixture("text/reference_plan.mgl"));
    QVERIFY(text.find("MGL 1") != std::string::npos);
    QVERIFY(text.find("TRACK LEAD") != std::string::npos);
}

void TestMglAst::hostileIdentifiersRefused() {
    for (const char* bad : {"../x", "C:\\\\x", "http://x", "$(cmd)", "a;b", "a b"}) {
        std::string text = std::string(R"({"mgl_version":1,"tracks":[{"name":"T","engine":")") + bad + R"("}]})";
        auto r = loadJson(text);
        QVERIFY2(!r.ok(), bad);
        QVERIFY2(hasCodeAt(r.diagnostics, "mgl.schema.identifier", "/tracks/0/engine"), describe(r.diagnostics).c_str());
    }
    auto r = loadJson(R"({"mgl_version":1,"tracks":[{"name":"T","params":{"../p":1}}]})");
    QVERIFY(hasCodeAt(r.diagnostics, "mgl.schema.identifier", "/tracks/0/params/..~1p"));
}

void TestMglAst::resourceLimits() {
    QElapsedTimer timer;
    timer.start();
    {   // oversize (each refusal is timed: < 1 s, SC-004)
        std::string big = R"({"mgl_version":1,"title":")" + std::string((1u << 20), 'x') + "\"}";
        auto r = loadJson(big);
        QVERIFY(!r.ok());
        QCOMPARE(r.diagnostics[0].code, std::string("mgl.schema.too_large"));
        QVERIFY(timer.restart() < 1000);
    }
    {   // deep
        std::string deep = R"({"mgl_version":1,"title":)";
        for (int i = 0; i < 40; ++i) deep += "[";
        for (int i = 0; i < 40; ++i) deep += "]";
        deep += "}";
        auto r = loadJson(deep);
        QVERIFY(!r.ok());
        QCOMPARE(r.diagnostics[0].code, std::string("mgl.schema.too_deep"));
        QVERIFY(timer.restart() < 1000);
    }
    {   // too many elements
        std::string many = R"({"mgl_version":1,"title":[)";
        for (int i = 0; i < 100001; ++i) { if (i) many += ","; many += "0"; }
        many += "]}";
        auto r = loadJson(many);
        QVERIFY(!r.ok());
        QCOMPARE(r.diagnostics[0].code, std::string("mgl.schema.too_many_elements"));
        QVERIFY(timer.restart() < 1000);
    }
    {   // diagnostic cap
        std::string text = R"({"mgl_version":1,"sections":[)";
        for (int i = 0; i < 150; ++i) { if (i) text += ","; text += R"({"name":"9","bars":1})"; }
        text += "]}";
        auto r = loadJson(text);
        QVERIFY(!r.ok());
        QCOMPARE(r.diagnostics.size(), std::size_t(101));
        QCOMPARE(r.diagnostics.back().code, std::string("mgl.too_many_diagnostics"));
        QCOMPARE(countCode(r.diagnostics, "mgl.schema.identifier"), std::size_t(100));
    }
    QVERIFY(timer.elapsed() < 1000);
}

void TestMglAst::titleEncodingAndProgrammaticDepth() {
    // Non-ASCII titles are inert UTF-8 data and survive the canonical round trip.
    auto ok = loadJson("{\"mgl_version\":1,\"title\":\"\xC3\x89t\xC3\xA9 \xE2\x99\xAA\"}");
    QVERIFY2(ok.ok(), describe(ok.diagnostics).c_str());
    QCOMPARE(*ok.document->title, std::string("\xC3\x89t\xC3\xA9 \xE2\x99\xAA"));
    QVERIFY(sameAst(*loadJson(dumpCanonical(*ok.document)).document, *ok.document));
    // A programmatic Json title with invalid UTF-8 (overlong encoding) is refused.
    Json bad = Json::object();
    bad["mgl_version"] = Json(1);
    bad["title"] = Json(std::string("\xC0\xAF"));
    auto r = fromJson(bad);
    QVERIFY(!r.ok());
    QVERIFY(hasCodeAt(r.diagnostics, "mgl.schema.encoding", "/title"));
    // Programmatic harmony groups nested beyond maxDepth are refused without unbounded recursion.
    Json bars = Json(JsonArray{Json(JsonArray{Json("C")})});
    for (int i = 0; i < 200; ++i) {
        JsonObject g;
        g["repeat"] = Json(1);
        g["bars"] = bars;
        bars = Json(JsonArray{Json(std::move(g))});
    }
    Json doc = Json::object();
    doc["mgl_version"] = Json(1);
    JsonObject h;
    h["name"] = Json("main");
    h["bars"] = bars;
    doc["harmonies"] = Json(JsonArray{Json(std::move(h))});
    auto deep = fromJson(doc);
    QVERIFY(!deep.ok());
    QCOMPARE(countCode(deep.diagnostics, "mgl.schema.too_deep"), std::size_t(1));
}

void TestMglAst::diagnosticFormatting() {
    Diagnostic d{Severity::Error, "mgl.schema.type", "expected integer", "/ppq", {}, "write 480"};
    QCOMPARE(formatDiagnostic(d), std::string("/ppq: error mgl.schema.type: expected integer (hint: write 480)"));
    Diagnostic t{Severity::Warning, "mgl.lex.x", "msg", "", SourceLocation{3, 14, 40}, ""};
    QCOMPARE(formatDiagnostic(t), std::string("3:14: warning mgl.lex.x: msg"));
    DiagnosticSink sink(2);
    sink.error("a", "1"); sink.warning("b", "2"); sink.error("c", "3"); sink.error("d", "4");
    QCOMPARE(sink.diagnostics().size(), std::size_t(3));
    QVERIFY(sink.full());
    QCOMPARE(sink.diagnostics().back().code, std::string("mgl.too_many_diagnostics"));
}

MG_QTEST_GUILESS_MAIN(test_mgl_ast, TestMglAst)
#include "test_mgl_ast.moc"
