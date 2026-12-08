// evidence.r7_entries_unit: unit tests of the shared entry utilities of mg_evidence (tools/evidence/entries/).
//   MG-944 T003: pyRound(x, 9) (and 2) equals CPython round() bit for bit on boundary values (ties, values just under
//                and over a half, negative zero, large magnitudes); expected values computed with CPython 3.12.
//   MG-943 T004: readRunInput lists a studio-written file read from inside the run folder with its sha256, returns
//                nullopt for an absent file without listing it, and refuses a path outside the run folder (exit 7
//                entry.refused.outside_run) before reading; `entry analyze` returns the list as `inputs_read`.
//   MG-943 T015 / MG-944 T015: the R8 test-mode throw hook (`__raise` test override) gives exit 1
//                entry.analysis_error "<type>: ..."; refused in registered mode (exit 7) like every test override.
// Prints "r7_entries_unit: OK" when every check passes; exit 1 otherwise.
#include "canonjson.h"
#include "cli.h"
#include "entries/entry.h"
#include "entries/pyjson.h"
#include "files.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace ent = mgevidence::entries;
namespace fs = std::filesystem;
using mgevidence::EvidenceError;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cout << "FAIL: " << what << "\n";
    }
}

// CPython 3.12: round(x, d) for boundary values, as float.hex() bit patterns.
struct RoundCase {
    double x;
    int digits;
    std::uint64_t bits;
};

void roundTests() {
    const RoundCase cases[] = {
        {0.125, 2, std::bit_cast<std::uint64_t>(0x1.eb851eb851eb8p-4)},           // exact tie: half to even (0.12)
        {0.375, 2, std::bit_cast<std::uint64_t>(0x1.851eb851eb852p-2)},           // exact tie: half to even (0.38)
        {2.675, 2, std::bit_cast<std::uint64_t>(0x1.55c28f5c28f5cp+1)},           // binary just under the half (2.67)
        {5e-10, 9, std::bit_cast<std::uint64_t>(0x1.12e0be826d695p-30)},          // just over the half (1e-09)
        {1.0000000005, 9, std::bit_cast<std::uint64_t>(0x1.000000044b830p+0)},    // 1.000000001
        {0.1234567895, 9, std::bit_cast<std::uint64_t>(0x1.f9add3739635fp-4)},    // 0.123456789
        {123.4567890125, 9, std::bit_cast<std::uint64_t>(0x1.edd3c07faed94p+6)},  // 123.456789012
        {1.5e-9, 9, std::bit_cast<std::uint64_t>(0x1.12e0be826d695p-30)},         // 1e-09
        {2.5e-9, 9, std::bit_cast<std::uint64_t>(0x1.9c511dc3a41dfp-29)},         // 3e-09
        {0.3333333335, 9, std::bit_cast<std::uint64_t>(0x1.5555554f9b516p-2)},    // 0.333333333
        {1e300, 9, std::bit_cast<std::uint64_t>(0x1.7e43c8800759cp+996)},         // large magnitude unchanged
    };
    for (const auto& c : cases) {
        const double got = ent::pyRound(c.x, c.digits);
        expect(std::bit_cast<std::uint64_t>(got) == c.bits,
               "pyRound(" + std::to_string(c.x) + ", " + std::to_string(c.digits) + ") equals CPython round()");
    }
    const double nz = ent::pyRound(-2.5e-10, 9);  // CPython: -0.0
    expect(nz == 0.0 && std::signbit(nz), "pyRound(-2.5e-10, 9) is negative zero");
    const double z = ent::pyRound(-0.0, 9);
    expect(z == 0.0 && std::signbit(z), "pyRound(-0.0, 9) keeps the sign");
    expect(std::isnan(ent::pyRound(std::nan(""), 9)), "pyRound(nan) is nan");
    expect(std::isinf(ent::pyRound(INFINITY, 9)), "pyRound(inf) is inf");
}

std::string refusalCode(const ent::EntryInput& in, ent::EntryOutput& out, const std::string& rel) {
    try {
        ent::readRunInput(in, out, rel);
    } catch (const EvidenceError& e) {
        return std::to_string(e.exit) + " " + e.code;
    }
    return "none";
}

void readRunInputTests(const fs::path& tmp) {
    const fs::path run = tmp / "run";
    fs::create_directories(run / "cases" / "c1");
    mgevidence::writeBytes(run / "cases" / "c1" / "labels.json", "{\"occurrences\": []}");
    mgevidence::writeBytes(tmp / "outside.json", "{}");
    ent::EntryInput in;
    in.runDir = run;
    ent::EntryOutput out;
    const auto got = ent::readRunInput(in, out, "cases/c1/labels.json");
    expect(got && *got == "{\"occurrences\": []}", "inputs_read: an inside file is read");
    expect(out.inputsRead.size() == 1 && out.inputsRead.asArray()[0]["path"].asString() == "cases/c1/labels.json" &&
               out.inputsRead.asArray()[0]["sha256"].asString() == mgevidence::sha256("{\"occurrences\": []}"),
           "inputs_read: the inside file is listed with its sha256");
    const auto same = ent::readRunInput(in, out, "cases/c1/../c1/labels.json");
    expect(same && out.inputsRead.size() == 2 && out.inputsRead.asArray()[1]["path"].asString() == "cases/c1/labels.json",
           "inputs_read: a normalised inside path is listed in its normal form");
    expect(!ent::readRunInput(in, out, "cases/c2/labels.json") && out.inputsRead.size() == 2,
           "inputs_read: an absent inside file is nullopt and not listed");
    for (const std::string rel : {"../outside.json", "cases/../../outside.json", "", "."})
        expect(refusalCode(in, out, rel) == "7 entry.refused.outside_run",
               "inputs_read: '" + rel + "' is refused exit 7 entry.refused.outside_run");
    expect(refusalCode(in, out, mgevidence::pathToUtf8(fs::absolute(tmp / "outside.json"))) ==
               "7 entry.refused.outside_run",
           "inputs_read: an absolute path is refused exit 7 entry.refused.outside_run");
    expect(out.inputsRead.size() == 2, "inputs_read: a refused path is never listed");
}

mg::Json cli(const std::vector<std::string>& argv, int& code) {
    std::string out, err;
    std::vector<std::string> args = argv;
    args.push_back("--json");
    code = mgevidence::runCli(args, out, err);
    const auto doc = mgevidence::parseJson(out);
    return doc ? *doc : mg::Json();
}

void hookTests(const fs::path& tmp) {
    const fs::path run = tmp / "hook-run";
    fs::create_directories(run);
    mgevidence::writeBytes(run / "steps.json",
                           "{\"schema\": \"mg.entry.steps/1\", \"run_id\": \"unit\", \"entry\": \"E58\", \"steps\": {}}");
    mgevidence::writeBytes(tmp / "raise.json", "{\"__raise\": \"ZeroDivisionError\"}");
    mgevidence::writeBytes(tmp / "raise-bad.json", "{\"__raise\": 3}");
    const std::string runArg = mgevidence::pathToUtf8(run), root = mgevidence::pathToUtf8(tmp);
    int code = 0;
    mg::Json env = cli({"entry", "analyze", "--entry", "E58", "--run", runArg, "--mode", "dry", "--root", root,
                        "--test-overrides", mgevidence::pathToUtf8(tmp / "raise.json")},
                       code);
    expect(code == 1 && env["error"]["code"].asString() == "entry.analysis_error" &&
               env["error"]["message"].asString().rfind("ZeroDivisionError: ", 0) == 0,
           "raise hook: dry analyze ends exit 1 entry.analysis_error with the planted type");
    env = cli({"entry", "analyze", "--entry", "E58", "--run", runArg, "--mode", "registered", "--root", root,
               "--test-overrides", mgevidence::pathToUtf8(tmp / "raise.json")},
              code);
    expect(code == 7 && env["error"]["code"].asString() == "entry.refused.overrides_registered",
           "raise hook: refused in registered mode (exit 7 entry.refused.overrides_registered)");
    env = cli({"entry", "analyze", "--entry", "E58", "--run", runArg, "--mode", "dry", "--root", root,
               "--test-overrides", mgevidence::pathToUtf8(tmp / "raise-bad.json")},
              code);
    expect(code == 5, "raise hook: a non-string type name is refused (exit 5)");
    env = cli({"entry", "describe", "--entry", "E58", "--test-overrides", mgevidence::pathToUtf8(tmp / "raise.json")},
              code);
    expect(code == 0 && !env["result"]["constants"].contains("__raise"), "raise hook: describe lists no __raise constant");
}

}  // namespace

int main() {
    std::error_code ec;
    const fs::path tmp = fs::temp_directory_path(ec) / ("mg-r7-entries-unit-" + std::to_string(std::rand()));
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp, ec);
    roundTests();
    readRunInputTests(tmp);
    hookTests(tmp);
    fs::remove_all(tmp, ec);
    if (failures) {
        std::cout << "r7_entries_unit: " << failures << " checks failed\n";
        return 1;
    }
    std::cout << "r7_entries_unit: OK\n";
    return 0;
}
