// MG-1023 (the refactor plan F08-1): shared error vocabulary, the canonical exit-code table and its subsets, the boundary
// mappings and the ASCII string helpers. Expected values are typed here by hand.
//   util_errors_text_check errors | text | exit_table_agree | error_boundaries
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/errors.h"
#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mgl/exit_codes.h"
#include "mg_test_main.h"
#include "studio_core.h"
#include "../../../src/cli_ws/ws_cli.h"
#ifdef MG_UTIL_WITH_TOOLS
#include "error_map.h"
#include "repo_check.h"
#endif

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

void errorsCase() {
    namespace err = mg::err;
    const std::vector<std::string_view> named = {"io.not_found", "io.too_large", "io.read", "io.write", "io.rename",
                                                 "json.duplicate_key", "json.int_range", "json.utf8", "proc.start",
                                                 "proc.timeout", "proc.output_cap"};
    for (auto n : named) expect(err::isRegistered(n), "registered " + std::string(n));
    for (std::size_t i = 0; i < err::kRegisteredCodes.size(); ++i) {
        const auto c = err::kRegisteredCodes[i];
        expect(err::isWellFormedCode(c), "well formed " + std::string(c));
        bool fam = false;
        for (auto f : err::kFamilies) fam = fam || (c.substr(0, c.find('.')) == f);
        expect(fam, "family of " + std::string(c));
        for (std::size_t j = i + 1; j < err::kRegisteredCodes.size(); ++j)
            expect(err::kRegisteredCodes[j] != c, "unique " + std::string(c));
    }
    for (std::string_view bad : {"IO.x", "io", "io.", ".x", "io.x.y", "1o.x"})
        expect(!err::isWellFormedCode(bad), "not well formed " + std::string(bad));
    expect(!err::isRegistered("io.nothing"), "unregistered");
    const mg::Error e = err::makeError(err::kIoRead, "cannot open");
    expect(e.code == "io.read" && e.message == "cannot open", "makeError");
    expect(err::inFamily(e, "io"), "inFamily io");
    expect(!err::inFamily(e, "i"), "inFamily i");
    expect(!err::inFamily(err::makeError("io.not", "m"), "io.not"), "inFamily io.not");
    const mg::Error c = err::withContext(err::makeError(err::kIoRead, "cannot open"), "C:/x/song.mid");
    expect(c.code == "io.read" && c.message == "cannot open: C:/x/song.mid", "withContext");
    expect(err::withContext(err::makeError(err::kIoRead, ""), "C:/x").message == "C:/x", "withContext empty");
    const mg::Result<int> bad = mg::Result<int>::fail("io.read", "m");
    const mg::Result<int> good = 7;
    expect(err::valueOr(bad, 3) == 3 && err::valueOr(good, 3) == 7, "valueOr");
}

void textCase() {
    namespace t = mg::text;
    expect(t::asciiLower("AbC\xC3\x89") == "abc\xC3\x89", "asciiLower");
    expect(t::trim(" \t\r\n x y \f\v") == "x y", "trim");
    expect(t::trim(" \t ").empty(), "trim blank");
    const auto parts = t::split("a,,b,", ',');
    expect(parts == std::vector<std::string>{"a", "", "b", ""}, "split");
    expect(t::join(parts, ",") == "a,,b,", "join round trip");
    expect(t::replaceAll("aXbX", "X", "YY") == "aYYbYY", "replaceAll");
    expect(t::replaceAll("aXbX", "", "YY") == "aXbX", "replaceAll empty needle");
    expect(t::crlfToLf("a\r\nb\rc\n") == "a\nb\rc\n", "crlfToLf");
    expect(t::asciiLower("").empty() && t::trim("").empty() && t::replaceAll("", "x", "y").empty() &&
               t::crlfToLf("").empty(),
           "empty inputs");
    expect(t::split("", ',') == std::vector<std::string>{""}, "split empty");
    expect(t::join({}, ",").empty(), "join empty");
    // MG-1023 T023 (SC-005): at least three hand-written cases per helper.
    expect(t::asciiLower("MiDi-42_X") == "midi-42_x", "asciiLower mixed");
    expect(t::asciiLower("[@Z`]") == "[@z`]", "asciiLower neighbours of A-Z unchanged");
    expect(t::trim("abc") == "abc" && t::trim("\t a b\n") == "a b", "trim more");
    expect(t::split("abc", ',') == std::vector<std::string>{"abc"}, "split no separator");
    expect(t::split(",", ',') == std::vector<std::string>{"", ""}, "split separator only");
    expect(t::join({"x"}, ", ") == "x" && t::join({"a", "b", "c"}, "--") == "a--b--c", "join more");
    expect(t::replaceAll("aaa", "aa", "b") == "ba", "replaceAll non-overlapping, left to right");
    expect(t::crlfToLf("\r\n\r\n") == "\n\n" && t::crlfToLf("\r\r\n") == "\r\n" && t::crlfToLf("x\r") == "x\r",
           "crlfToLf more");
}

std::vector<mg::exitcode::Row> rowsOf(const std::vector<mg::studio::ExitRow>& rows) {
    std::vector<mg::exitcode::Row> out;
    for (const auto& r : rows) out.push_back({r.code, r.key});
    return out;
}

void exitTableCase() {
    namespace x = mg::exitcode;
    const std::vector<std::pair<int, std::string_view>> canon = {
        {0, "ok"},     {1, "internal"}, {2, "usage"},   {3, "io"},
        {4, "parse"},  {5, "validation"}, {6, "export"}, {7, "refused"},
        {8, "consent_required"}, {9, "budget"}, {10, "provider_failure"}};
    expect(x::kTable.size() == canon.size(), "table size");
    for (std::size_t i = 0; i < canon.size() && i < x::kTable.size(); ++i)
        expect(x::kTable[i].code == canon[i].first && x::kTable[i].key == canon[i].second,
               "canonical row " + std::to_string(i));
    for (const auto& [name, rows] :
         std::vector<std::pair<std::string, std::vector<x::Row>>>{{"studio", rowsOf(mg::studio::exitTable())},
                                                                  {"legacy", rowsOf(mg::studio::legacyExitTable())},
                                                                  {"workspace", rowsOf(mg::studio::workspaceExitTable())}}) {
        const auto d = x::disagreements(name, rows);
        expect(d.empty(), name + " table agrees" + (d.empty() ? "" : ": " + d.front()));
    }
    using mg::mgl::CliExit;
    const std::vector<x::Row> mgl = {{static_cast<int>(CliExit::Ok), "ok"},
                                     {static_cast<int>(CliExit::Usage), "usage"},
                                     {static_cast<int>(CliExit::Io), "io"},
                                     {static_cast<int>(CliExit::Parse), "parse"},
                                     {static_cast<int>(CliExit::Validation), "validation"},
                                     {static_cast<int>(CliExit::Generation), "generation"}};
    expect(x::disagreements("mgl", mgl).empty(), "mgl agrees");
    expect(mg::wscli::kExitRefused == 7 && mg::studio::kExitProvider == 10, "subset constants");
    expect(x::kRepoCheckTable[0].code == 0 && x::kRepoCheckTable[0].key == "ok" && x::kRepoCheckTable[1].code == 1 &&
               x::kRepoCheckTable[1].key == "defects" && x::kRepoCheckTable[2].code == 2 &&
               x::kRepoCheckTable[2].key == "error",
           "repo_check table");
    const auto planted1 = x::disagreements("planted", {{0, "ok"}, {3, "usage"}});
    expect(planted1 == std::vector<std::string>{"planted: 3 usage"}, "planted usage=3 reported");
    const auto planted2 = x::disagreements("planted2", {{8, "refused"}, {7, "refused"}});
    expect(planted2 == std::vector<std::string>{"planted2: 8 refused"}, "planted refused=8 reported");
    expect(x::keyOf(11).empty() && !x::agrees(11, "ok"), "unknown code");
}

#ifdef MG_UTIL_WITH_TOOLS
void boundariesCase() {
    struct Exp {
        std::string code;
        int exit;
        std::string envelope;
    };
    const std::vector<Exp> cases = {
        {"io.not_found", 3, "evidence.io.not_found"},   {"io.too_large", 3, "evidence.io.too_large"},
        {"io.read", 3, "evidence.io.read"},             {"io.write", 3, "evidence.io.write"},
        {"io.rename", 3, "evidence.io.rename"},         {"json.duplicate_key", 5, "evidence.validation.json"},
        {"json.int_range", 5, "evidence.validation.json"}, {"json.utf8", 5, "evidence.validation.json"},
        {"proc.start", 1, "evidence.internal.proc"},    {"proc.timeout", 1, "evidence.internal.proc"},
        {"proc.output_cap", 1, "evidence.internal.proc"}, {"midi.truncated", 1, "evidence.internal.unmapped"},
        {"zzz", 1, "evidence.internal.unmapped"}};
    for (const auto& c : cases) {
        const mg::Error e{c.code, "msg"};
        const auto ev = mgevidence::fromHelperError(e);
        expect(ev.exit == c.exit && ev.code == c.envelope && std::string(ev.what()) == c.code + ": msg",
               "evidence mapping " + c.code);
        expect(ev.exit != 0, "evidence never 0 for " + c.code);
        const int rc = mg::repo_check::exitForHelperError(e);
        expect(rc == 2, "repo_check mapping " + c.code);
    }
}
#endif

}  // namespace

MG_TEST_MAIN_ARGS(util_errors_text_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "errors")
        errorsCase();
    else if (mode == "text")
        textCase();
    else if (mode == "exit_table_agree")
        exitTableCase();
#ifdef MG_UTIL_WITH_TOOLS
    else if (mode == "error_boundaries")
        boundariesCase();
#endif
    else {
        std::cerr << "usage: util_errors_text_check errors|text|exit_table_agree|error_boundaries\n";
        return 2;
    }
    if (g_failures) return 1;
    std::cout << "errors_text_check: OK\n";
    return 0;
}
