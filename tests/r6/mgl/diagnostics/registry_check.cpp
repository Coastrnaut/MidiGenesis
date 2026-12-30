// MG-735 (R6-169) core.r6_mgl_diag_registry: every diagnostic code literal in src/mgl is registered (source scan), every
// registered code appears in the sources, every entry is complete and has a seed or an `unreachable` note. In-memory
// negatives: a planted unregistered code, a duplicate code, an unknown stage and an entry with neither seed nor note.
//   mg_core_tests r6_mgl_diag_registry ROOT
// mg_core only (Qt-free), offline, reads files under ROOT only, writes nothing.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/diagnostic_registry.h"

namespace {
namespace fs = std::filesystem;
std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
bool isKey(const std::string& c) {
    for (const auto& k : mg::mgl::nonDiagnosticKeys())
        if (k.key == c) return true;
    return false;
}
// Codes in `text` that are neither registered nor named non-diagnostic keys.
std::vector<std::string> unregisteredIn(const std::string& text) {
    std::vector<std::string> out;
    for (const auto& c : mg::mgl::scanDiagnosticCodes(text))
        if (!mg::mgl::findDiagnosticCode(c) && !isKey(c)) out.push_back(c);
    return out;
}
bool hasDefect(const std::vector<std::string>& ds, const std::string& needle) {
    for (const auto& d : ds)
        if (d.find(needle) != std::string::npos) return true;
    return false;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_diag_registry, int argc, char** argv) {
    using namespace mg::mgl;
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_diag_registry ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };
    // 1. Source scan.
    std::set<std::string> scanned;
    std::size_t files = 0;
    for (const fs::path& dir : {root / "src" / "mgl", root / "include" / "midigenesis" / "mgl"}) {
        if (!fs::is_directory(dir)) {
            fail("missing directory " + dir.generic_string());
            continue;
        }
        for (const auto& entry : fs::directory_iterator(dir)) {
            const auto ext = entry.path().extension().string();
            if (ext != ".cpp" && ext != ".h") continue;
            ++files;
            const std::string text = readFile(entry.path());
            for (const auto& c : scanDiagnosticCodes(text)) scanned.insert(c);
            for (const auto& c : unregisteredIn(text)) fail("unregistered code " + c + " in " + entry.path().filename().string());
        }
    }
    // The registry's own files hold every code; count only the emitting sources for the reverse check.
    std::set<std::string> emitted;
    std::string emitting;
    for (const auto& entry : fs::directory_iterator(root / "src" / "mgl")) {
        const auto name = entry.path().filename().string();
        if (name == "diagnostic_registry.cpp" || name == "diagnostic_census.cpp" || entry.path().extension() != ".cpp") continue;
        const std::string text = readFile(entry.path());
        for (const auto& c : scanDiagnosticCodes(text)) emitted.insert(c);
        emitting += text;
    }
    // A code that a header names as a constant (`kNameReservedCode = "mgl.name.reserved"`) counts when a source uses the constant.
    for (const auto& entry : fs::directory_iterator(root / "include" / "midigenesis" / "mgl")) {
        std::istringstream lines(readFile(entry.path()));
        for (std::string line; std::getline(lines, line);) {
            const auto eq = line.find(" = \"mgl.");
            std::size_t from = std::string::npos;
            for (const std::string type : {"inline constexpr const char* ", "inline constexpr std::string_view "})
                if (const auto at = line.find(type); at != std::string::npos) from = at + type.size();
            if (from == std::string::npos || eq == std::string::npos) continue;
            if (emitting.find(line.substr(from, eq - from)) == std::string::npos) continue;
            for (const auto& c : scanDiagnosticCodes(line)) emitted.insert(c);
        }
    }
    for (const auto& e : diagnosticRegistry())
        if (!emitted.count(e.code)) fail("registered code " + e.code + " does not appear in src/mgl outside the registry");
    for (const auto& k : nonDiagnosticKeys())
        if (findDiagnosticCode(k.key)) fail("non-diagnostic key " + k.key + " is also registered");

    // 2. Structure.
    const auto defects = checkRegistry(diagnosticRegistry(), diagnosticSeeds());
    for (const auto& d : defects) fail("registry: " + d);
    std::size_t seeded = 0, unreachable = 0, dead = 0;
    std::set<std::string> seedCodes;
    for (const auto& s : diagnosticSeeds()) seedCodes.insert(s.code);
    for (const auto& e : diagnosticRegistry()) {
        if (seedCodes.count(e.code)) ++seeded;
        else ++unreachable;
        if (e.unreachable.rfind("dead:", 0) == 0) ++dead;
        if (e.severity.empty() || e.stage.empty() || e.hint.empty() || e.rule.empty()) fail("incomplete entry " + e.code);
    }
    for (const auto& s : diagnosticSeeds()) {
        const auto in = seedInstance(s, 0);
        if (in.text.empty()) fail("seed " + s.code + " gives an empty input");
    }

    // 3. Negatives (in memory).
    int planted = 0, detected = 0;
    {
        ++planted;
        const std::string src = "sink.error(\"mgl.sem.range\", \"x\");\nsink.error(\"mgl.sem.planted_unregistered\", \"y\");\nconst char* p = \"mgl.parse.\";\n";
        const auto u = unregisteredIn(src);
        if (u.size() == 1 && u[0] == "mgl.sem.planted_unregistered") ++detected;
        else fail("planted unregistered code not detected exactly");
    }
    auto copy = diagnosticRegistry();
    {
        ++planted;
        auto r = copy;
        r.push_back(r.front());
        if (hasDefect(checkRegistry(r, diagnosticSeeds()), "duplicate code " + r.front().code)) ++detected;
        else fail("planted duplicate code not detected");
    }
    {
        ++planted;
        auto r = copy;
        r.front().stage = "nowhere";
        if (hasDefect(checkRegistry(r, diagnosticSeeds()), "unknown stage 'nowhere'")) ++detected;
        else fail("planted unknown stage not detected");
    }
    {
        ++planted;
        auto r = copy;
        DiagnosticCodeInfo e{"mgl.sem.planted_orphan", "semantic", "error", "never", "semantic checks", "x", ""};
        r.push_back(e);
        if (hasDefect(checkRegistry(r, diagnosticSeeds()), "mgl.sem.planted_orphan: neither a seed nor an unreachable note")) ++detected;
        else fail("planted entry without seed or note not detected");
    }
    if (failures) {
        std::fprintf(stderr, "r6_mgl_diag_registry: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_diag_registry: OK files %zu scanned codes %zu registered %zu seeded %zu unreachable %zu (dead %zu) planted %d/%d\n", files,
                scanned.size(), diagnosticRegistry().size(), seeded, unreachable, dead, detected, planted);
    return 0;
}
