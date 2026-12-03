// MG-161 MGL CLI: exit-code classification shared by `midigenesis mgl ...` (the commands themselves are exercised headlessly
// by the cli.mgl_* CTest entries). Expected classes are written by hand from the contract. Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/exit_codes.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
mgl::Diagnostic diag(const std::string& code, mgl::Severity s = mgl::Severity::Error) {
    mgl::Diagnostic d;
    d.code = code;
    d.severity = s;
    return d;
}
}  // namespace

class TestMglCli : public QObject {
    Q_OBJECT
private slots:
    void classifiesEveryFamily();
    void highestErrorWins();
    void realPipelinesClassify();
};

void TestMglCli::classifiesEveryFamily() {
    const std::vector<std::pair<std::string, mgl::CliExit>> table = {
        {"mgl.lex.unexpected_char", mgl::CliExit::Parse},     {"mgl.parse.expected", mgl::CliExit::Parse},
        {"mgl.schema.unknown_field", mgl::CliExit::Parse},    {"mgl.migrate.newer_version", mgl::CliExit::Parse},
        {"mgl.tx.schema.type", mgl::CliExit::Parse},          {"mgl.decompile.midi", mgl::CliExit::Parse},
        {"mgl.sem.unknown_engine", mgl::CliExit::Validation}, {"mgl.time.bar_range", mgl::CliExit::Validation},
        {"mgl.harm.locked", mgl::CliExit::Validation},        {"mgl.patch.locked_note", mgl::CliExit::Validation},
        {"mgl.compile.locked_track", mgl::CliExit::Validation}, {"mgl.tx.stale_revision", mgl::CliExit::Validation},
        {"mgl.tx.locked_section", mgl::CliExit::Validation},  {"mgl.preview.too_large", mgl::CliExit::Validation},
        {"mgl.compile.engine_failed", mgl::CliExit::Generation}, {"mgl.compile.invalid_score", mgl::CliExit::Generation},
        {"mgl.compile.too_large", mgl::CliExit::Generation},  {"mgl.fmt.unrepresentable", mgl::CliExit::Generation},
    };
    for (const auto& [code, want] : table) QVERIFY2(mgl::exitClassOf(code) == want, code.c_str());
    QCOMPARE(static_cast<int>(mgl::CliExit::Ok), 0);
    QCOMPARE(static_cast<int>(mgl::CliExit::Usage), 2);
    QCOMPARE(static_cast<int>(mgl::CliExit::Io), 3);
    QCOMPARE(static_cast<int>(mgl::CliExit::Parse), 4);
    QCOMPARE(static_cast<int>(mgl::CliExit::Validation), 5);
    QCOMPARE(static_cast<int>(mgl::CliExit::Generation), 6);
}

void TestMglCli::highestErrorWins() {
    QVERIFY(mgl::cliExitCode({}) == mgl::CliExit::Ok);
    QVERIFY(mgl::cliExitCode({diag("mgl.compile.engine_failed", mgl::Severity::Warning), diag("x", mgl::Severity::Note)}) == mgl::CliExit::Ok);
    QVERIFY(mgl::cliExitCode({diag("mgl.parse.expected"), diag("mgl.sem.range")}) == mgl::CliExit::Validation);
    QVERIFY(mgl::cliExitCode({diag("mgl.sem.range"), diag("mgl.compile.invalid_score")}) == mgl::CliExit::Generation);
}

void TestMglCli::realPipelinesClassify() {
    auto parse = mgl::parseText("MGL 1\nTRACK A { ENGINE \n");
    QVERIFY(!parse.ok());
    QVERIFY(mgl::cliExitCode(parse.diagnostics) == mgl::CliExit::Parse);
    auto doc = mgl::parseText("MGL 1\nSECTION S 2 BARS\nTRACK A { ENGINE no_such_engine }\n");
    QVERIFY(doc.ok());
    auto c = mgl::compile(*doc.document);
    QVERIFY(!c.ok());
    QVERIFY(mgl::cliExitCode(c.diagnostics) == mgl::CliExit::Validation);
    auto drums = mgl::parseText("MGL 1\nSECTION S 2 BARS\nTRACK D { ENGINE drums_rock; ROLE drums; CHANNEL 1 }\n");
    QVERIFY(drums.ok());
    auto g = mgl::compile(*drums.document);
    QVERIFY(!g.ok());
    QVERIFY2(mgl::cliExitCode(g.diagnostics) == mgl::CliExit::Generation, g.diagnostics.empty() ? "" : g.diagnostics.back().code.c_str());
}

MG_QTEST_GUILESS_MAIN(test_mgl_cli, TestMglCli)
#include "test_mgl_cli.moc"
