// MG-148 MGL lexical grammar: golden token streams (from an independent reference tokenizer), located
// diagnostics for malformed input, resource caps and seeded random-input robustness.
// Slots are declared in the class and defined out of line so moc never parses raw string literals.
#include "mg_test_main.h"
#include <QtTest>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/random.h"
#include "midigenesis/mgl/lexer.h"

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
}  // namespace

class TestMglLexer : public QObject {
    Q_OBJECT
private slots:
    // US1
    void goldenCases();
    void textFixtureMatchesGolden();
    void deterministic();
    void valuesAndKeywords();
    void lineEndingsBomAndColumns();
    void emptyAndCommentOnly();
    // US2
    void malformedCases();
    void recoveryKeepsLocations();
    void diagnosticsAreActionable();
    // US3
    void sizeAndTokenCaps();
    void wordStringAndDiagnosticCaps();
    void invalidUtf8();
    void largeInputIsFast();
    void seededRandomInputs();
};

void TestMglLexer::goldenCases() {
    QDir dir(fixture("lex"));
    const auto files = dir.entryList({"*.mgl"}, QDir::Files, QDir::Name);
    QVERIFY(files.size() >= 8);
    for (const auto& f : files) {
        const std::string src = readFile(dir.filePath(f));
        QString base = f;
        base.chop(4);
        const std::string expected = stripCr(readFile(dir.filePath(base + ".tokens")));
        QVERIFY2(!expected.empty(), qPrintable(f));
        auto r = lex(src);
        QVERIFY2(r.diagnostics.empty(), qPrintable(f + ": " + QString::fromStdString(located(r.diagnostics))));
        QCOMPARE(QString::fromStdString(dumpTokens(r.tokens)), QString::fromStdString(expected));
    }
}

void TestMglLexer::textFixtureMatchesGolden() {
    auto r = lex(readFile(fixture("text/reference_plan.mgl")));
    QVERIFY(r.ok());
    QCOMPARE(QString::fromStdString(dumpTokens(r.tokens)), QString::fromStdString(stripCr(readFile(fixture("lex/reference_plan.tokens")))));
}

void TestMglLexer::deterministic() {
    const std::string src = readFile(fixture("lex/symbols_chords.mgl"));
    QCOMPARE(dumpTokens(lex(src).tokens), dumpTokens(lex(src).tokens));
}

void TestMglLexer::valuesAndKeywords() {
    auto r = lex("PARAM a = -3 TEMPO 96.5 COMPOSITION \"t\\u{E9}\" 1/8t track Track TRACK");
    QVERIFY(r.ok());
    const auto& t = r.tokens;
    QCOMPARE(t.size(), std::size_t(13));
    QCOMPARE(t[3].kind, TokenKind::Integer);
    QCOMPARE(t[3].intValue, std::int64_t(-3));
    QCOMPARE(t[5].kind, TokenKind::Decimal);
    QCOMPARE(t[5].number, 96.5);
    QCOMPARE(t[7].kind, TokenKind::String);
    QCOMPARE(t[7].text, std::string("t\xC3\xA9"));
    QCOMPARE(t[8].kind, TokenKind::Fraction);
    QCOMPARE(t[8].text, std::string("1/8t"));
    QCOMPARE(t[9].kind, TokenKind::Identifier);
    QCOMPARE(t[10].kind, TokenKind::Identifier);
    QCOMPARE(t[11].kind, TokenKind::Keyword);
    QCOMPARE(keywords().size(), std::size_t(53));  // 32 (MG-148) + 4 (MG-152) + 4 (MG-153) + 5 (MG-154) + 8 (MG-155)
    QVERIFY(std::is_sorted(keywords().begin(), keywords().end()));
    for (const char* k : {"MGL", "TRACK", "BPM", "BARS", "BEAT", "SECTIONS"}) QVERIFY2(isKeyword(k), k);
    for (const char* k : {"track", "Track", "R", "x2", "D_MINOR"}) QVERIFY2(!isKeyword(k), k);
    QCOMPARE(std::string(tokenKindName(TokenKind::DotDot)), std::string("DotDot"));
}

void TestMglLexer::lineEndingsBomAndColumns() {
    // CRLF / lone CR / BOM cases live here rather than in fixture files: git autocrlf would normalise them.
    auto r = lex("A\r\nB\rC\nD");
    QVERIFY(r.ok());
    for (int i = 0; i < 4; ++i) {
        QCOMPARE(r.tokens[static_cast<std::size_t>(i)].loc.line, i + 1);
        QCOMPARE(r.tokens[static_cast<std::size_t>(i)].loc.column, 1);
    }
    auto bom = lex("\xEF\xBB\xBFMGL 1");
    QVERIFY(bom.ok());
    QCOMPARE(bom.tokens[0].loc.column, 1);
    QCOMPARE(bom.tokens[1].loc.column, 5);
    auto wide = lex("\"\xC3\xA9\xE2\x99\xAA\" X");  // two code points inside the string
    QVERIFY(wide.ok());
    QCOMPARE(wide.tokens[1].loc.column, 6);
    QCOMPARE(wide.tokens[1].loc.offset, std::size_t(8));
    auto tab = lex("\tX");
    QCOMPARE(tab.tokens[0].loc.column, 2);
}

void TestMglLexer::emptyAndCommentOnly() {
    for (const char* src : {"", "   \n\t", "// only\n", "/* a */ /* b */", "\xEF\xBB\xBF"}) {
        auto r = lex(src);
        QVERIFY2(r.ok(), src);
        QCOMPARE(r.tokens.size(), std::size_t(1));
        QCOMPARE(r.tokens[0].kind, TokenKind::EndOfInput);
    }
}

void TestMglLexer::malformedCases() {
    auto manifest = Json::parse(stripCr(readFile(fixture("lex/errors.json"))));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 15);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        auto r = lex(c["input"].asString());
        std::string expected;
        for (const auto& e : c["expect"].asArray()) expected += e.asString() + "\n";
        QVERIFY2(!r.ok(), name.c_str());
        QCOMPARE(QString::fromStdString(located(r.diagnostics)), QString::fromStdString(expected));
        QCOMPARE(r.tokens.back().kind, TokenKind::EndOfInput);
    }
}

void TestMglLexer::recoveryKeepsLocations() {
    auto r = lex("TEMPO $ 128\nCOMPOSITION \"x\ny");
    QCOMPARE(r.diagnostics.size(), std::size_t(2));
    QCOMPARE(r.tokens[1].kind, TokenKind::Integer);
    QCOMPARE(r.tokens[1].loc.column, 9);
    QCOMPARE(r.tokens[3].text, std::string("y"));  // erroneous string produced no token
    QCOMPARE(r.tokens[3].loc.line, 3);
}

void TestMglLexer::diagnosticsAreActionable() {
    auto r = lex("ENGINE $x\n# c\nA / B");
    QCOMPARE(r.diagnostics.size(), std::size_t(3));
    for (const auto& d : r.diagnostics) {
        QVERIFY(!d.message.empty());
        QVERIFY(!d.hint.empty());
        QVERIFY(d.location.known());
    }
    QVERIFY(r.diagnostics[0].hint.find("no expressions") != std::string::npos);
    QVERIFY(r.diagnostics[1].hint.find("//") != std::string::npos);
    QVERIFY(formatDiagnostic(r.diagnostics[0]).rfind("1:8: error mgl.lex.unexpected_char", 0) == 0);
}

void TestMglLexer::sizeAndTokenCaps() {
    QElapsedTimer timer;  // SC-003: each refusal < 1 s
    std::string big((1u << 20) + 1, ' ');
    timer.start();
    auto r = lex(big);
    QVERIFY(timer.elapsed() < 1000);
    QCOMPARE(r.diagnostics.size(), std::size_t(1));
    QCOMPARE(r.diagnostics[0].code, std::string("mgl.lex.too_large"));
    QCOMPARE(r.tokens.size(), std::size_t(1));

    LexLimits small;
    small.maxTokens = 10;
    std::string many;
    for (int i = 0; i < 20; ++i) many += "A ";
    auto t = lex(many, small);
    QCOMPARE(t.tokens.size(), std::size_t(11));
    QCOMPARE(t.diagnostics.size(), std::size_t(1));
    QCOMPARE(t.diagnostics[0].code, std::string("mgl.lex.too_many_tokens"));
    QCOMPARE(t.diagnostics[0].location.column, 21);

    std::string dflt;
    dflt.reserve(400010);
    for (int i = 0; i < 200001; ++i) dflt += "; ";
    timer.restart();
    auto d = lex(dflt);
    QVERIFY(timer.elapsed() < 1000);
    QCOMPARE(d.tokens.size(), std::size_t(200001));
    QCOMPARE(countCode(d.diagnostics, "mgl.lex.too_many_tokens"), std::size_t(1));
}

void TestMglLexer::wordStringAndDiagnosticCaps() {
    auto w = lex(std::string(65, 'a') + " B");
    QCOMPARE(w.diagnostics.size(), std::size_t(1));
    QCOMPARE(w.diagnostics[0].code, std::string("mgl.lex.word_too_long"));
    QCOMPARE(w.tokens.size(), std::size_t(2));
    QVERIFY(lex(std::string(64, 'a')).ok());

    auto s = lex("\"" + std::string(4097, 'x') + "\" B");
    QCOMPARE(s.diagnostics.size(), std::size_t(1));
    QCOMPARE(s.diagnostics[0].code, std::string("mgl.lex.string_too_long"));
    QCOMPARE(s.tokens.size(), std::size_t(2));
    QVERIFY(lex("\"" + std::string(4096, 'x') + "\"").ok());

    auto many = lex(std::string(150, '$'));
    QCOMPARE(many.diagnostics.size(), std::size_t(101));
    QCOMPARE(many.diagnostics.back().code, std::string("mgl.too_many_diagnostics"));
}

void TestMglLexer::invalidUtf8() {
    struct Case { std::string src; int col; };
    const Case cases[] = {{"A \xC0\xAF", 3}, {"AB \xED\xA0\x80", 4}, {"\xE2\x82", 1}, {"X\x80", 2}, {"// c \xFF", 6}, {"\"\xF5\x80\x80\x80\"", 2}};
    for (const auto& c : cases) {
        auto r = lex(c.src);
        QVERIFY(!r.ok());
        QCOMPARE(r.diagnostics[0].code, std::string("mgl.lex.invalid_utf8"));
        QCOMPARE(r.diagnostics[0].location.column, c.col);
        QCOMPARE(r.tokens.size(), std::size_t(1));
    }
    QVERIFY(lex("COMPOSITION \"\xF0\x9F\x8E\xB5\"").ok());
}

void TestMglLexer::largeInputIsFast() {
    const std::string unit = readFile(fixture("lex/punctuation_ranges.mgl"));
    std::string big;
    while (big.size() + unit.size() < (1u << 20)) big += unit;
    QElapsedTimer timer;
    timer.start();
    LexLimits roomy;  // the default 200000-token cap would (correctly) refuse this many tokens
    roomy.maxTokens = 1000000;
    auto r = lex(big, roomy);
    const auto ms = timer.elapsed();
    QVERIFY(r.ok());
    QVERIFY(r.tokens.size() > 30000);
    QVERIFY2(ms < 1000, qPrintable(QString::number(ms)));
}

void TestMglLexer::seededRandomInputs() {
    QDir dir(fixture("lex"));
    std::vector<std::string> seeds;
    for (const auto& f : dir.entryList({"*.mgl"}, QDir::Files, QDir::Name)) seeds.push_back(readFile(dir.filePath(f)));
    seeds.push_back("COMPOSITION \"a\\u{E9}\" /* x */ 1/8t3:2 F#4..G#5 { } [ ] ; , | = $");
    RandomStream rng(148);
    const char alphabet[] = "ABCDEFGtxr#b0123456789/.:-+()\"\\{}[];,|= \n\r\t$*u";
    for (int iter = 0; iter < 5000; ++iter) {
        std::string src;
        if (iter % 2 == 0) {
            const int len = rng.range(0, 160);
            for (int k = 0; k < len; ++k) {
                if (rng.chance(0.05)) src.push_back(static_cast<char>(rng.range(0, 255)));
                else src.push_back(alphabet[rng.below(sizeof(alphabet) - 1)]);
            }
        } else {
            src = seeds[rng.below(seeds.size())];
            const int edits = rng.range(1, 8);
            for (int e = 0; e < edits && !src.empty(); ++e) {
                const std::size_t pos = rng.below(src.size());
                switch (rng.range(0, 2)) {
                    case 0: src[pos] = alphabet[rng.below(sizeof(alphabet) - 1)]; break;
                    case 1: src.erase(pos, 1); break;
                    default: src.insert(pos, 1, static_cast<char>(rng.range(0, 255))); break;
                }
            }
        }
        auto r = lex(src);
        QVERIFY(!r.tokens.empty());
        QCOMPARE(r.tokens.back().kind, TokenKind::EndOfInput);
        int eofs = 0;
        for (const auto& t : r.tokens) {
            if (t.kind == TokenKind::EndOfInput) ++eofs;
            QVERIFY(t.loc.line >= 1 && t.loc.column >= 1 && t.loc.offset <= src.size());
        }
        QCOMPARE(eofs, 1);
        QVERIFY(r.diagnostics.size() <= 101);
        for (const auto& d : r.diagnostics) QVERIFY(d.location.known() && !d.code.empty());
    }
}

MG_QTEST_GUILESS_MAIN(test_mgl_lexer, TestMglLexer)
#include "test_mgl_lexer.moc"
