// MG-984 core.r7_linux_build_part1 / MG-985 core.r7_linux_build_part2 (Round 7 L1): mg_core made portable for GCC and
// Clang by review. Three steps, all of which must pass:
//   1. self-test: one planted source text per rule of r7_portable_source.h is reported with that rule, and a text whose
//      violations sit only in comments and literals is not reported;
//   2. the portable-source scan over the part's directories reports no finding;
//   3. part1 only: the dev-fixture outputs equal the pins taken from the Windows x64 MSVC Release build of the
//      unchanged base (before any part 1 source edit): canonical MIDI (SMF bytes) of the MGL compile fixtures and
//      canonical MGL text of the MGL format fixtures. Compared on every platform; a mismatch off Windows is a
//      cross-platform finding (fixed in its own feature, MG-994..MG-999), never a pin change.
// Passing does not prove that a Linux build succeeds or is warning-clean (first run by the Linux CI job, MG-993).
// MG-2769 core.unspecified_order: the mode `order` plants its own cases and then compares every use of an ordering function
// or container whose order the standard leaves open, in the folders of both parts, with the reviewed list
// tests/core_standalone/order_sites.tsv (specs/2769-*/contracts/order-and-receipts.md).
// Usage: r7_linux_build_check <part1|part2|order> <repository root> [<fixture dir>]   (fixture dir required for part1)
// Exit 0 OK, 1 a failed step, 2 usage error, missing directory or unreadable input.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "r7_portable_source.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;
namespace rp = mg::r7portable;

rp::Part partNamed(const std::string& name) {
    rp::Part p;
    p.name = name;
    if (name == "part1") {
        p.dirs = {"src/core", "src/midi", "src/mgl", "src/theory", "src/export",
                  "include/midigenesis/core", "include/midigenesis/midi", "include/midigenesis/mgl",
                  "include/midigenesis/theory", "include/midigenesis/export"};
        p.allowlist = {
            {"src/core/build_provenance.cpp",
             "reports the MSVC /fp mode from _M_FP_* with a portable #else that reads the configured flag"},
            {"src/core/portable_math.cpp",
             "MSVC and Clang float_control pragmas with the STDC FP_CONTRACT OFF fallback for GCC"},
            {"src/export/package.cpp", "names the MSVC compiler in the package environment block only under _MSC_VER"},
        };
        // The platform seam (MG-986) is the one place for platform conditionals.
        p.excluded = {"include/midigenesis/core/platform.h"};
    } else if (name == "part2") {
        p.dirs = {"src/generators", "src/analysis", "src/evolution", "src/composer",
                  "include/midigenesis/generators", "include/midigenesis/analysis", "include/midigenesis/evolution",
                  "include/midigenesis/composer"};
    }
    return p;
}

// Step 1: planted texts. The closure of a planted text is its own includes.
bool selfTest() {
    struct Planted {
        const char* name;
        const char* rule;  // expected rule, or "" for the text that must not be reported
        const char* text;
    };
    const Planted cases[] = {
        {"win_header", "win-header", "#include <windows.h>\nint f() { return 0; }\n"},
        {"msvc_construct", "msvc-construct", "#pragma warning(disable: 4996)\n__forceinline int f() { return 1; }\n"},
        {"ms_crt", "ms-crt", "#include <cstdio>\nvoid f(char* b) { sprintf_s(b, 4, \"%d\", 1); }\n"},
        {"platform_macro", "platform-macro", "#ifdef _WIN32\nint f();\n#endif\n"},
        {"std_header", "std-header", "#include <string>\nauto f() { return std::make_tuple(1, 2); }\n"},
        {"std_header_cctype", "std-header", "#include <string>\nbool f(char c) { return std::isdigit(c) != 0; }\n"},
        {"comments_and_literals", "",
         "#include <string>\n// #include <windows.h> and _WIN32 and std::make_tuple in a comment\n"
         "/* __declspec(dllexport) sprintf_s */\nconst char* s = \"_MSC_VER std::sort <windows.h>\";\n"
         "const char* r = R\"x(std::isdigit _WIN32)x\";\nchar c = '_';\nint n = 1'000;\n"},
    };
    bool ok = true;
    for (const auto& c : cases) {
        const rp::Source src = rp::makeSource(std::string("planted/") + c.name + ".cpp", c.text);
        std::set<std::string> headers;
        for (const auto& inc : src.includes)
            if (inc.angle) headers.insert(inc.target);
        const auto f = rp::scanSource(src, headers, false);
        const std::string want = c.rule;
        if (want.empty()) {
            if (!f.empty()) {
                std::cout << "FAIL self-test " << c.name << ": reported " << f.front().rule << " " << f.front().detail << "\n";
                ok = false;
            } else {
                std::cout << "self-test " << c.name << ": not reported\n";
            }
            continue;
        }
        bool caught = false;
        for (const auto& x : f) caught = caught || x.rule == want;
        if (caught) {
            std::cout << "self-test " << c.name << ": caught " << want << "\n";
        } else {
            std::cout << "FAIL self-test " << c.name << ": " << want << " not reported\n";
            ok = false;
        }
    }
    return ok;
}

// Step 3 pins (part1): taken from the Windows x64 MSVC Release build of feat/mg-983-985-linux-build at the
// unchanged base (main 3b357b5b3 merged plus MG-983, which changes no MSVC flag), before any part 1 source edit.
const std::map<std::string, std::string>& part1Pins() {
    static const std::map<std::string, std::string> p = {
        // PINS-BEGIN
        {"mgl/compile/exact.mgl~smf", "d4be283553bf74a023f58ff8acbfff8e052950929014809894df593cc72df376"},
        {"mgl/compile/reference.mgl~smf", "9ddb17396ba18e8d2e78898054c8a4b6d0d88de53670a238fe42b777374122e6"},
        {"mgl/format/extended.canonical.mgl~mgl", "8cdba61a93a36c377490807acb3fde6173d7bbb02f0ce6f4abbae4324bc9e05b"},
        {"mgl/format/extended.loose.mgl~mgl", "8cdba61a93a36c377490807acb3fde6173d7bbb02f0ce6f4abbae4324bc9e05b"},
        // PINS-END
    };
    return p;
}

bool readText(const fs::path& p, std::string& out) { return rp::readFile(p, out); }

// MG-2769: planted sources and lists of the order mode, each with the exact lines it must report.
bool orderSelfTest() {
    struct Planted {
        const char* name;
        const char* source;
        const char* list;
        std::vector<std::string> want;
    };
    const std::string tieId = "an open-tie note starts with the MG id of its follow-up";
    const Planted cases[] = {
        {"unlisted_sort", "#include <algorithm>\nvoid f(int* a) {\n    std::sort(a, a + 2);\n}\n", "",
         {"FINDING planted.cpp:3 unspecified-order sort"}},
        {"ranges_and_heap", "void f(V& v) {\n  std::ranges::sort(v);\n  std :: push_heap(v.begin(), v.end());\n}\n", "",
         {"FINDING planted.cpp:2 unspecified-order sort", "FINDING planted.cpp:3 unspecified-order push_heap"}},
        {"unqualified_call", "void f(V& v) { sort(v.begin(), v.end()); }\n", "", {"FINDING planted.cpp:1 unspecified-order sort"}},
        {"unordered_container", "#include <unordered_map>\nstd::unordered_map<int, int> m;\n", "",
         {"FINDING planted.cpp:2 unspecified-order unordered_map"}},
        {"not_a_use",
         "// std::sort(a, b)\nconst char* s = \"std::sort(a, b)\";\nvoid f(V& v) { std::stable_sort(v.begin(), v.end()); v.sort(1); int sort = 0; }\n",
         "", {}},
        {"listed", "  std::sort(a, b);\nint x;\n std::sort(a, b);\n", "# comment\nplanted.cpp\t2\tvalues\tnumbers\tstd::sort(a, b);\n", {}},
        {"count_too_small", "std::sort(a, b);\nstd::sort(a, b);\n", "planted.cpp\t1\tvalues\tnumbers\tstd::sort(a, b);\n",
         {"FINDING planted.cpp:2 unspecified-order sort"}},
        {"stale_row", "int x;\n", "planted.cpp\t1\tvalues\tnumbers\tstd::sort(a, b);\n", {"STALE planted.cpp std::sort(a, b);"}},
        {"unknown_reason", "int x;\n", "planted.cpp\t1\tfine\tnumbers\tstd::sort(a, b);\n", {"BAD ROW 1 unknown reason 'fine'"}},
        {"open_tie_without_id", "int x;\n", "planted.cpp\t1\topen-tie\tlater\tstd::sort(a, b);\n", {"BAD ROW 1 " + tieId}},
        {"missing_column", "int x;\n", "planted.cpp\t1\tvalues\tstd::sort(a, b);\n",
         {"BAD ROW 1 needs five columns: file, count, reason, note, line"}},
        {"row_twice", "std::sort(a, b);\n", "planted.cpp\t1\tvalues\tn\tstd::sort(a, b);\nplanted.cpp\t1\tvalues\tn\tstd::sort(a, b);\n",
         {"BAD ROW 2 rows are sorted by file and line text, each once"}},
    };
    bool ok = true;
    for (const auto& c : cases) {
        const rp::OrderResult r = rp::checkOrder({rp::makeSource("planted.cpp", c.source)}, c.list);
        if (r.problems == c.want) {
            std::cout << "self-test " << c.name << ": as expected\n";
            continue;
        }
        ok = false;
        std::cout << "FAIL self-test " << c.name << ": reported " << r.problems.size() << " lines, expected " << c.want.size() << "\n";
        for (const auto& p : r.problems) std::cout << "  got " << p << "\n";
    }
    return ok;
}

int checkOrderSites(const fs::path& root) {
    const bool selfOk = orderSelfTest();
    std::string list;
    if (!readText(root / "tests/core_standalone/order_sites.tsv", list)) {
        std::cout << "FAIL cannot read tests/core_standalone/order_sites.tsv\n";
        return 2;
    }
    std::vector<rp::Source> sources;
    for (const char* partName : {"part1", "part2"}) {
        const rp::Part part = partNamed(partName);
        for (const auto& dir : part.dirs) {
            if (!fs::is_directory(root / dir)) {
                std::cout << "FAIL missing directory " << dir << "\n";
                return 2;
            }
            for (const auto& file : rp::sourceFiles(root / dir)) {
                std::string text;
                const std::string rel = rp::relOf(root, file);
                if (!readText(file, text)) {
                    std::cout << "FAIL cannot read " << rel << "\n";
                    return 2;
                }
                sources.push_back(rp::makeSource(rel, text));
            }
        }
    }
    const rp::OrderResult r = rp::checkOrder(sources, list);
    for (const auto& p : r.problems) std::cout << p << "\n";
    if (selfOk && r.problems.empty()) {
        std::cout << "r7_linux_build_check: OK (order: " << sources.size() << " files, " << r.sites << " listed sites, " << r.openTies
                  << " open ties)\n";
        return 0;
    }
    std::cout << "r7_linux_build_check: FAILED (order: " << r.problems.size() << " problems)\n";
    return 1;
}

// Returns 0 when all pins match, 1 on a mismatch or a fixture that does not compile/format, 2 on unreadable input.
int checkPins(const fs::path& fixtures) {
    std::map<std::string, std::string> got;
    for (const char* f : {"mgl/compile/exact.mgl", "mgl/compile/reference.mgl"}) {
        std::string text;
        if (!readText(fixtures / f, text)) {
            std::cout << "FAIL cannot read fixture " << f << "\n";
            return 2;
        }
        auto parsed = mgl::parseText(text);
        if (!parsed.ok()) {
            std::cout << "FAIL fixture " << f << " does not parse\n";
            return 1;
        }
        auto compiled = mgl::compile(*parsed.document);
        if (!compiled.ok()) {
            std::cout << "FAIL fixture " << f << " does not compile\n";
            return 1;
        }
        got[std::string(f) + "~smf"] = sha256Hex(midi::writeSmf(midi::compositionToSmf(*compiled.composition)));
    }
    for (const char* f : {"mgl/format/extended.loose.mgl", "mgl/format/extended.canonical.mgl"}) {
        std::string text;
        if (!readText(fixtures / f, text)) {
            std::cout << "FAIL cannot read fixture " << f << "\n";
            return 2;
        }
        auto formatted = mgl::formatSource(text, mgl::OutputForm::Text);
        if (!formatted.ok()) {
            std::cout << "FAIL fixture " << f << " does not format\n";
            return 1;
        }
        got[std::string(f) + "~mgl"] = sha256Hex(*formatted.text);
    }
    int rc = 0;
    for (const auto& [key, hash] : got) {
        auto it = part1Pins().find(key);
        if (it == part1Pins().end()) {
            std::cout << "FAIL PIN " << key << " " << hash << " has no pin\n";
            rc = 1;
        } else if (it->second != hash) {
            std::cout << "FAIL PIN " << key << " " << hash << " MISMATCH (pin " << it->second << ")\n";
            rc = 1;
        } else {
            std::cout << "PIN " << key << " " << hash << " ok\n";
        }
    }
    if (part1Pins().size() != got.size()) {
        std::cout << "FAIL " << part1Pins().size() << " pins for " << got.size() << " outputs\n";
        rc = 1;
    }
    return rc;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_linux_build_check, int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: r7_linux_build_check <part1|part2|order> <repository root> [<fixture dir>]\n";
        return 2;
    }
    const std::string partName = argv[1];
    if (partName == "order") return checkOrderSites(fs::path(argv[2]));
    if (partName != "part1" && partName != "part2") {
        std::cerr << "r7_linux_build_check: unknown part '" << partName << "'\n";
        return 2;
    }
    if (partName == "part1" && argc < 4) {
        std::cerr << "r7_linux_build_check: part1 needs the fixture directory\n";
        return 2;
    }
    const fs::path root = fs::path(argv[2]);

    const bool selfOk = selfTest();
    const rp::Part part = partNamed(partName);
    const rp::ScanResult scan = rp::scanPart(root, part);
    if (!scan.error.empty()) {
        std::cout << "FAIL " << scan.error << "\n";
        return 2;
    }
    for (const auto& f : scan.findings)
        std::cout << "FINDING " << f.file << ":" << f.line << " [" << f.rule << "] " << f.detail << "\n";

    int pinRc = 0;
    if (partName == "part1") pinRc = checkPins(fs::path(argv[3]));
    if (pinRc == 2) return 2;

    if (selfOk && scan.findings.empty() && pinRc == 0) {
        std::cout << "r7_linux_build_check: OK (" << partName << ": " << scan.files << " files, 0 findings"
                  << (partName == "part1" ? ", " + std::to_string(part1Pins().size()) + " pins" : std::string()) << ")\n";
        return 0;
    }
    std::cout << "r7_linux_build_check: FAILED (" << partName << ": " << scan.findings.size() << " findings)\n";
    return 1;
}
