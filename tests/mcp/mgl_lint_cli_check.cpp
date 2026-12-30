// MG-5331: `midigenesis mgl validate --lint --json` answers ok false, with an error finding, for every plan that the plan check
// refuses, and gives the same errors as the MCP tool mgl.lint. The real program is started; offline.
//   mgl_lint_cli_check refused CLI WORK_DIR
//   mgl_lint_cli_check once                    the shared step: each error once, all counted, the list bounded
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/lint.h"

using mg::Json;
namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

struct Plan {
    const char* name;
    std::string text;
    int exit;
    const char* code;       // the error that must be a finding; empty for a good plan
    const char* briefGenre; // the genre that the brief states; empty: no brief
};

const std::string kGood =
    "MGL 1\nKEY C_MAJOR\nSECTION S 2 BARS\nTHEME T { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK A { ROLE lead; THEME T }\n";

// A good plan with one warning (mgl.compile.no_effect) for each of 110 themes that no track plays: more than the list of messages holds.
std::string manyWarnings() {
    std::string s = kGood;
    for (int i = 0; i < 110; ++i) s += "THEME U" + std::to_string(i) + " { MOTIF C5 E5 G5 C5; RHYTHM 1/4 1/4 1/4 1/4; DEVELOPMENT INVERSION }\n";
    return s;
}

std::vector<Plan> plans() {
    return {{"good", kGood, 0, "", ""},
            {"many_warnings", manyWarnings(), 0, "", ""},
            // a patch note over a theme note of the same pitch
            {"overlap", "MGL 1\nSECTION S 2 BARS\nTHEME T { MOTIF C4; RHYTHM 1/4 }\nTRACK A { ROLE lead; THEME T }\n"
                        "PATCH TRACK A BARS 1..1 { NOTE C4 AT BAR 1 LENGTH 1/4 }\n", 5, "mgl.patch.overlap", ""},
            {"engine", "MGL 1\nSECTION A 4 BARS\nTRACK T { ENGINE bass_octav; ROLE bass }\n", 5, "mgl.sem.unknown_engine", ""},
            // the engine needs 12 semitones and gets 5
            {"register", "MGL 1\nKEY C_MAJOR\nSECTION VERSE 4 BARS\nHARMONY main { C | F | G | C }\n"
                         "TRACK LOW { ENGINE bass_octave; ROLE BASS; REGISTER E1..A1 }\n", 6, "mgl.compile.engine_failed", ""},
            {"brief", "MGL 1\nGENRE ROCK\n" + kGood.substr(6), 5, "mgl.sem.brief_genre_mismatch", "lofi"}};
}

// The error findings as "code@line:column", in the order of the answer.
std::string errorsOf(const Json& answer) {
    std::string out;
    for (const auto& f : answer["findings"].asArray())
        if (f["severity"].asString() == "error")
            out += f["rule"].asString() + "@" + std::to_string(f["line"].asInt()) + ":" + std::to_string(f["column"].asInt()) + " ";
    return out;
}
// The errors of the plan check that are no finding with the same code and place.
std::string missingIn(const Json& answer) {
    std::string out;
    for (const auto& d : answer["validation"].asArray()) {
        if (d["severity"].asString() != "error") continue;
        int n = 0;
        for (const auto& f : answer["findings"].asArray())
            n += f["severity"].asString() == "error" && f["rule"].asString() == d["code"].asString() && f["line"].asInt() == d["line"].asInt() &&
                 f["column"].asInt() == d["column"].asInt() && f["message"].asString() == d["message"].asString();
        if (n != 1) out += d["code"].asString() + " (" + std::to_string(n) + " times) ";
    }
    return out;
}

int refused(const std::string& exe, const fs::path& work) {
    fs::remove_all(work);
    fs::create_directories(work);
    const auto registry = mg::mcp::builtinRegistry();
    int wrongYes = 0;
    for (const Plan& p : plans()) {
        const std::string who = p.name;
        const fs::path file = work / (who + ".mgl");
        std::ofstream(file, std::ios::binary) << p.text;
        std::vector<std::string> args{"mgl", "validate", file.string(), "--lint", "--json"};
        if (*p.briefGenre) {
            const fs::path brief = work / (who + ".json");
            Json hints = Json::object();
            hints["genre"] = Json(std::string(p.briefGenre));
            Json b = Json::object();
            b["hints"] = hints;
            std::ofstream(brief, std::ios::binary) << b.dump();
            args.insert(args.end(), {"--brief", brief.string()});
        }
        std::fflush(nullptr);
        const auto run = mg::platform::runCommand(exe, args, mg::platform::CommandOptions{});
        check(run.exitCode == p.exit, who + ": exit code " + std::to_string(run.exitCode) + ", want " + std::to_string(p.exit) + ": " + run.err);
        const auto parsed = Json::parse(run.out);
        check(parsed.ok(), who + ": the answer is JSON: " + run.out.substr(0, 200));
        if (!parsed.ok()) continue;
        const Json& cli = parsed.value();
        const bool good = p.exit == 0;
        check(cli["validationOk"].asBool(!good) == good, who + ": validationOk as before");
        check(cli["ok"].asBool(!good) == good, who + ": ok is " + (good ? "false for a good plan" : "true for a refused plan"));
        wrongYes += !good && cli["ok"].asBool(false);
        check((cli["errors"].asInt() > 0) == !good, who + ": errors is " + std::to_string(cli["errors"].asInt()));
        check(missingIn(cli).empty(), who + ": errors of the plan check that are not one finding each: " + missingIn(cli));
        if (who == "many_warnings") {  // the list was cut, and nothing in it is an error, on the other routes too
            const auto plain = mg::platform::runCommand(exe, {"mgl", "validate", file.string(), "--json"}, mg::platform::CommandOptions{});
            const auto listed = Json::parse(plain.out);
            check(plain.exitCode == 0 && listed.ok(), who + ": validate --json accepts it: " + std::to_string(plain.exitCode));
            if (listed.ok()) {
                const Json& last = listed.value()["diagnostics"].asArray().back();
                check(listed.value()["ok"].asBool(false), who + ": validate --json answers ok");
                check(last["code"].asString() == "mgl.too_many_diagnostics" && last["severity"].asString() == "warning", who + ": the closing line is a warning: " + last.dump());
            }
            const auto lines = mg::platform::runCommand(exe, {"mgl", "validate", file.string(), "--lint"}, mg::platform::CommandOptions{});
            check(lines.exitCode == 0 && lines.out.find(" errors=0 ") != std::string::npos, who + ": the text output counts no error");
        }
        if (*p.code) check(errorsOf(cli).find(p.code) != std::string::npos, who + ": no finding " + p.code + ": " + errorsOf(cli));
        if (*p.briefGenre) continue;  // the MCP tool takes no brief
        Json a = Json::object();
        a["source"] = Json(p.text);
        mg::mcp::ToolContext ctx;
        const auto o = registry.call("mgl.lint", a, ctx);
        check(o && !o->isError, who + ": mgl.lint answers");
        if (!o || o->isError) continue;
        const Json& mcp = o->structured;
        check(mcp["ok"].asBool() == cli["ok"].asBool() && mcp["errors"].asInt() == cli["errors"].asInt(), who + ": ok and errors as mgl.lint");
        check(errorsOf(mcp) == errorsOf(cli), who + ": the command lists " + errorsOf(cli) + "but mgl.lint " + errorsOf(mcp));
    }
    if (failures) {
        std::printf("refused plans that answer ok true: %d\n", wrongYes);
        return 1;
    }
    std::printf("mgl_lint_cli_check refused: OK\n");
    return 0;
}

mg::mgl::Diagnostic error(int line, const char* code, mg::mgl::Severity severity = mg::mgl::Severity::Error) {
    mg::mgl::Diagnostic d;
    d.severity = severity;
    d.code = code;
    d.message = "line " + std::to_string(line);
    d.location.line = line;
    d.location.column = 1;
    return d;
}

int once() {
    using mg::mgl::Severity;
    mg::mgl::LintReport lint;
    mg::mgl::LintFinding known;
    known.rule = "mgl.a";
    known.severity = Severity::Error;
    known.message = "the lint's own words";
    known.location.line = 1;
    known.location.column = 1;
    lint.findings.push_back(known);
    // known to the lint; new; the same again; the same code in another line; a warning, which is no error
    std::vector<mg::mgl::Diagnostic> checked{error(1, "mgl.a"), error(2, "mgl.b"), error(2, "mgl.b"), error(3, "mgl.b"), error(4, "mgl.c", Severity::Warning)};
    Json answer = mg::mgl::lintReportJson(lint);
    mg::mgl::addCheckErrors(answer, mg::mgl::checkErrorsNotInLint(lint, checked));
    check(errorsOf(answer) == "mgl.a@1:1 mgl.b@2:1 mgl.b@3:1 ", "each error once, the lint's first: " + errorsOf(answer));
    check(answer["errors"].asInt() == 3 && answer["warnings"].asInt() == 0, "3 errors and no warning: " + answer.dump());
    check(answer["findings"].asArray().front()["message"].asString() == "the lint's own words", "the lint's finding stays");
    check(!answer["ok"].asBool(true), "ok is false");

    // Nothing to add: the answer stays as it was.
    const Json before = mg::mgl::lintReportJson(mg::mgl::LintReport{});
    Json same = before;
    mg::mgl::addCheckErrors(same, mg::mgl::checkErrorsNotInLint(mg::mgl::LintReport{}, {error(4, "mgl.c", Severity::Warning)}));
    check(same.dump() == before.dump() && same["ok"].asBool(), "a plan with a warning only answers as before: " + same.dump());

    // More errors than the list holds.
    std::vector<mg::mgl::Diagnostic> many;
    const int count = static_cast<int>(mg::mgl::kMaxLintFindings) + 50;
    for (int i = 1; i <= count; ++i) many.push_back(error(i, "mgl.d"));
    Json full = before;
    mg::mgl::addCheckErrors(full, mg::mgl::checkErrorsNotInLint(mg::mgl::LintReport{}, many));
    check(full["errors"].asInt() == count, "all errors are counted: " + std::to_string(full["errors"].asInt()));
    check(full["findings"].asArray().size() == mg::mgl::kMaxLintFindings + 1, "the list keeps its limit");

    // The closing line of a cut list is an error only when the whole list had one, also behind the cut.
    std::vector<mg::mgl::Diagnostic> cut(150, error(1, "mgl.c", Severity::Warning));
    std::vector<mg::mgl::Diagnostic> cutWithError = cut;
    cutWithError.back().severity = Severity::Error;
    mg::mgl::boundDiagnostics(cut);
    mg::mgl::boundDiagnostics(cutWithError);
    check(cut.size() == 101 && !mg::mgl::hasErrors(cut), "150 warnings: cut, and no error");
    check(cutWithError.size() == 101 && cutWithError.back().severity == Severity::Error, "an error behind the cut is still told");
    if (failures) return 1;
    std::printf("mgl_lint_cli_check once: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_lint_cli_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "refused" && argc == 4) return refused(argv[2], argv[3]);
    if (which == "once") return once();
    std::printf("usage: mgl_lint_cli_check refused CLI WORK_DIR | once\n");
    return 2;
}
