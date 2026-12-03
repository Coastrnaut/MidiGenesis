// MG-149 MGL parser: text -> canonical AST roundtrip against independently produced JSON twins, located
// diagnostics with recovery, bounded nesting and hostile-input refusal. Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>

#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/random.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
using namespace mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll().toStdString();
}
std::string stripCr(std::string s) {
    std::string out;
    for (char c : s) if (c != '\r') out.push_back(c);
    return out;
}
QString fixture(const QString& rel) { return QStringLiteral(MG_FIXTURE_DIR) + "/mgl/" + rel; }
std::string located(const std::vector<Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += d.code + "@" + std::to_string(d.location.line) + ":" + std::to_string(d.location.column) + "\n";
    return s;
}
std::string describe(const std::vector<Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += formatDiagnostic(d) + "\n";
    return s;
}
}  // namespace

class TestMglParser : public QObject {
    Q_OBJECT
private slots:
    // US1
    void textTwinsRoundtripToCanonicalJson();
    void syntaxVariantsAreEquivalent();
    void keywordsAsNamesAndDefaults();
    void sourceLocationsAttached();
    void parseAnyDispatches();
    // US2
    void malformedCases();
    void hintsAndNoDocumentOnError();
    void schemaRevalidationAndDuplicates();
    // US3
    void deepNestingRefused();
    void bracketBombsBounded();
    void oversizedInputRefused();
    void seededMutations();
};

void TestMglParser::textTwinsRoundtripToCanonicalJson() {
    QDir dir(fixture("text"));
    const auto files = dir.entryList({"*.mgl"}, QDir::Files, QDir::Name);
    int twins = 0;
    for (const auto& f : files) {
        QString base = f;
        base.chop(4);
        const std::string json = stripCr(readFile(fixture("valid/" + base + ".json")));
        if (json.empty()) continue;
        ++twins;
        auto r = parseText(readFile(dir.filePath(f)));
        QVERIFY2(r.ok(), qPrintable(f + ": " + QString::fromStdString(describe(r.diagnostics))));
        QVERIFY2(r.diagnostics.empty(), qPrintable(f));
        QCOMPARE(QString::fromStdString(dumpCanonical(*r.document)), QString::fromStdString(json));
        auto loaded = loadJson(json);
        QVERIFY(loaded.ok());
        QVERIFY(sameAst(*loaded.document, *r.document));
        // JSON -> AST -> JSON roundtrip of the parsed document.
        auto again = loadJson(dumpCanonical(*r.document));
        QVERIFY(again.ok() && sameAst(*again.document, *r.document));
    }
    QVERIFY(twins >= 2);
}

void TestMglParser::syntaxVariantsAreEquivalent() {
    auto a = parseText("MGL 1\nTEMPO 128 BPM\nSECTION A 1 BAR\nTRACK T { ENGINE e; ROLE Lead; }");
    auto b = parseText("MGL 1;TEMPO 128;SECTION A 1 BARS;TRACK T{ENGINE e ROLE LEAD}");
    QVERIFY2(a.ok(), describe(a.diagnostics).c_str());
    QVERIFY2(b.ok(), describe(b.diagnostics).c_str());
    QVERIFY(sameAst(*a.document, *b.document));
    QCOMPARE(*a.document->tracks[0].role, std::string("lead"));
    QCOMPARE(a.document->tempos[0].bpm, 128.0);
}

void TestMglParser::keywordsAsNamesAndDefaults() {
    auto r = parseText("MGL 1\nSECTION THEME 32 BARS\nHARMONY { Dm }\nTHEME TRACK { MOTIF D4 }\n"
                       "TRACK SECTION { FOLLOW HARMONY REGISTER D2..D3; THEME TRACK; SECTIONS THEME }");
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    const auto& d = *r.document;
    QCOMPARE(d.sections[0].name, std::string("THEME"));
    QCOMPARE(d.harmonies[0].name, std::string("main"));
    QCOMPARE(d.themes[0].name, std::string("TRACK"));
    QCOMPARE(d.tracks[0].name, std::string("SECTION"));
    QVERIFY(d.tracks[0].follow.has_value());
    QCOMPARE(d.tracks[0].follow->target, std::string("main"));
    QCOMPARE(*d.tracks[0].registerLow, std::string("D2"));
    QCOMPARE(*d.tracks[0].theme, std::string("TRACK"));
    QCOMPARE(d.tracks[0].sections, std::vector<std::string>{"THEME"});
}

void TestMglParser::sourceLocationsAttached() {
    auto r = parseText("MGL 1\n\n  TRACK LEAD {\n    ENGINE contour_arch\n  }\nSECTION A 4 BARS");
    QVERIFY(r.ok());
    QCOMPARE(r.document->tracks[0].loc.line, 3);
    QCOMPARE(r.document->tracks[0].loc.column, 3);
    QCOMPARE(r.document->sections[0].loc.line, 6);
}

void TestMglParser::parseAnyDispatches() {
    const std::string json = stripCr(readFile(fixture("valid/reference_plan.json")));
    const std::string text = readFile(fixture("text/reference_plan.mgl"));
    auto j = parseAny(json);
    auto t = parseAny(text);
    QVERIFY(j.ok() && t.ok());
    QVERIFY(sameAst(*j.document, *t.document));
    auto bomJson = parseAny("\xEF\xBB\xBF  {\"mgl_version\":1}");
    QVERIFY(bomJson.ok());
    QVERIFY(!parseAny("{\"mgl_version\":2}").ok());
}

void TestMglParser::malformedCases() {
    auto manifest = Json::parse(stripCr(readFile(fixture("parse/errors.json"))));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 18);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        auto r = parseText(c["input"].asString());
        std::string expected;
        for (const auto& e : c["expect"].asArray()) expected += e.asString() + "\n";
        QVERIFY2(!r.ok(), name.c_str());
        QVERIFY2(located(r.diagnostics) == expected,
                 qPrintable(QString::fromStdString(name + ": expected\n" + expected + "got\n" + describe(r.diagnostics))));
    }
}

void TestMglParser::hintsAndNoDocumentOnError() {
    auto r = parseText("MGL 1\ntrack A { }");
    QVERIFY(!r.ok());
    QVERIFY(r.diagnostics[0].hint.find("uppercase") != std::string::npos);
    auto s = parseText("MGL 1\nTEMPO 120\nCOMPOSITION 5");
    QVERIFY(!s.ok());
    for (const auto& d : s.diagnostics) QVERIFY(!d.message.empty() && d.location.known());
    // A semantic-looking but syntactically valid plan is accepted (resolution is MG-150).
    QVERIFY(parseText("MGL 1\nTRACK A { ENGINE no_such_engine; THEME MISSING }").ok());
}

void TestMglParser::schemaRevalidationAndDuplicates() {
    // A schema-only rule (title <= 256 bytes) applies to text through the final re-validation.
    auto r = parseText("MGL 1\nTEMPO 100\nCOMPOSITION \"" + std::string(300, 'x') + "\"");
    QVERIFY(!r.ok());
    QCOMPARE(r.diagnostics.size(), std::size_t(1));
    QCOMPARE(r.diagnostics[0].code, std::string("mgl.schema.string_length"));
    QCOMPARE(r.diagnostics[0].path, std::string("/title"));
    QCOMPARE(r.diagnostics[0].location.line, 3);
    QCOMPARE(r.diagnostics[0].location.column, 1);
    for (const char* dup : {"KEY D_MINOR\nKEY E_MINOR", "PICKUP 1/4\nPICKUP 1/8", "PPQ 480\nPPQ 960", "MGL 1"}) {
        auto d = parseText(std::string("MGL 1\n") + dup);
        QVERIFY2(!d.ok(), dup);
        QCOMPARE(d.diagnostics.size(), std::size_t(1));
        QCOMPARE(d.diagnostics[0].code, std::string("mgl.parse.duplicate_statement"));
    }
}

void TestMglParser::deepNestingRefused() {
    std::string src = "MGL 1\nHARMONY { ";
    for (int i = 0; i < 40; ++i) src += "[ ";
    src += "C";
    for (int i = 0; i < 40; ++i) src += " ]";
    src += " }\nTEMPO x";
    QElapsedTimer timer;
    timer.start();
    auto r = parseText(src);
    QVERIFY(timer.elapsed() < 1000);
    QVERIFY(!r.ok());
    QCOMPARE(countCode(r.diagnostics, "mgl.parse.too_deep"), std::size_t(1));
    QCOMPARE(countCode(r.diagnostics, "mgl.parse.expected"), std::size_t(1));  // parsing continued after the group
    // Exactly at the limit (8 nested groups) is fine and reloads as JSON; one more level is refused.
    auto nested = [](int n) {
        std::string s = "MGL 1\nHARMONY { ";
        for (int i = 0; i < n; ++i) s += "[ ";
        s += "C";
        for (int i = 0; i < n; ++i) s += " ] x2";
        return s + " }";
    };
    auto atLimit = parseText(nested(8));
    QVERIFY2(atLimit.ok(), describe(atLimit.diagnostics).c_str());
    QVERIFY(loadJson(dumpCanonical(*atLimit.document)).ok());
    auto over = parseText(nested(9));
    QCOMPARE(countCode(over.diagnostics, "mgl.parse.too_deep"), std::size_t(1));
}

void TestMglParser::bracketBombsBounded() {
    for (const std::string& unit : {std::string("{"), std::string("["), std::string("}"), std::string("]")}) {
        std::string bomb = "MGL 1\nHARMONY { ";
        for (int i = 0; i < 100000; ++i) bomb += unit;
        QElapsedTimer timer;
        timer.start();
        auto r = parseText(bomb);
        QVERIFY2(timer.elapsed() < 1000, unit.c_str());
        QVERIFY(!r.ok());
        QVERIFY(r.diagnostics.size() <= 101);
    }
    std::string top(100000, '{');
    auto r = parseText("MGL 1\n" + top);
    QVERIFY(!r.ok());
    QVERIFY(r.diagnostics.size() <= 101);
}

void TestMglParser::oversizedInputRefused() {
    std::string big = "MGL 1\nCOMPOSITION \"x\"\n" + std::string(1u << 20, ' ');
    auto r = parseText(big);
    QVERIFY(!r.ok());
    QCOMPARE(r.diagnostics[0].code, std::string("mgl.lex.too_large"));
}

void TestMglParser::seededMutations() {
    std::vector<std::string> seeds = {readFile(fixture("text/reference_plan.mgl")), readFile(fixture("text/time_and_groups.mgl"))};
    const char alphabet[] = "{}[];,|=..ABCxR1/4tMGLTRACKTHEME \n\"#";
    RandomStream rng(149);
    int accepted = 0;
    for (int iter = 0; iter < 3000; ++iter) {
        std::string src = seeds[rng.below(seeds.size())];
        const int edits = rng.range(1, 6);
        for (int e = 0; e < edits && !src.empty(); ++e) {
            const std::size_t pos = rng.below(src.size());
            switch (rng.range(0, 3)) {
                case 0: src[pos] = alphabet[rng.below(sizeof(alphabet) - 1)]; break;
                case 1: src.erase(pos, rng.below(8) + 1); break;
                case 2: src.insert(pos, 1, alphabet[rng.below(sizeof(alphabet) - 1)]); break;
                default: src.insert(pos, src.substr(rng.below(src.size()), 12)); break;
            }
        }
        auto r = parseText(src);
        QCOMPARE(r.ok(), !hasErrors(r.diagnostics));
        QVERIFY(r.diagnostics.size() <= 101);
        if (r.ok()) {
            ++accepted;
            auto back = loadJson(dumpCanonical(*r.document));  // every accepted document is schema-valid
            QVERIFY2(back.ok(), describe(back.diagnostics).c_str());
        }
    }
    QVERIFY(accepted > 0);  // some mutations (e.g. inside strings or comments) stay valid
}

MG_QTEST_GUILESS_MAIN(test_mgl_parser, TestMglParser)
#include "test_mgl_parser.moc"
