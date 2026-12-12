// MG-924 (Round 7, G5a) core.r7_theory_fixtures_v1: the C++ port of the MG-725 version 1 theory fixture generator
// regenerates the committed fixtures byte for byte.
//  - dev split: every file equals tests/r6/theory/fixtures/dev (same names, same bytes), every sha256 equals the
//    manifest's dev.files and the dev set hash equals dev.set_sha256; 1 worker thread and 4 give the same bytes;
//  - test split (not committed): each of the manifest's test.groups has the same file count and set hash, and the
//    test set hash equals test.set_sha256;
//  - planted: one flipped byte in a copy of a generated test file changes its group hash (the comparison is live).
// Inputs: only the committed MG-725 fixtures, the frozen definitions file and regenerated output in memory; never a
// registered evaluation input or out/r6-holdout. Expected values come from the committed manifest (pinned by sha256),
// not from a round trip through this code.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "mg_test_main.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/theory/fixtures.h"

namespace fs = std::filesystem;
namespace fx = mg::theory::fixtures;

namespace {

int failures = 0;
int reported = 0;

void fail(const std::string& what) {
    ++failures;
    if (reported++ < 40) std::printf("FAIL %s\n", what.c_str());
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::map<std::string, std::string> hashes(const fx::FileMap& files, const std::string& prefix) {
    std::map<std::string, std::string> h;
    for (const auto& [p, b] : files) h[prefix + p] = mg::sha256Hex(b);
    return h;
}

std::string groupHash(const fx::Generated& g, const std::vector<std::string>& paths) {
    std::map<std::string, std::string> h;
    for (const auto& p : paths) h[p] = mg::sha256Hex(g.files.at(p));
    return fx::setHash(h);
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_theory_fixtures_v1_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r7_theory_fixtures_v1_check <tests/r6/theory/fixtures> <theory-definitions.md> [dev|test|all]\n");
        return 2;
    }
    const fs::path root = argv[1];
    const std::string defs = mg::sha256Hex(readFile(argv[2]));
    const std::string which = argc > 3 ? argv[3] : "all";
    auto manifest = mg::Json::parse(readFile(root / "manifest.json"));
    if (!manifest.ok()) {
        std::printf("FAIL manifest does not parse\n");
        return 1;
    }
    const mg::Json& man = manifest.value();
    if (man["definitions"]["sha256"].asString() != defs) fail("definitions sha256 differs from the manifest");

    if (which == "dev" || which == "all") {
        auto g4 = fx::generateV1("dev", defs, 4);
        if (!g4.ok()) {
            std::printf("FAIL dev generation: %s %s\n", g4.error().code.c_str(), g4.error().message.c_str());
            return 1;
        }
        const fx::FileMap& files = g4.value().files;
        std::map<std::string, std::string> committed;
        for (const auto& e : fs::directory_iterator(root / "dev")) committed[e.path().filename().string()] = readFile(e.path());
        int same = 0;
        for (const auto& [name, bytes] : committed) {
            auto it = files.find(name);
            if (it == files.end()) fail("dev file not regenerated: " + name);
            else if (it->second != bytes) fail("dev file differs from its regeneration: " + name);
            else ++same;
        }
        for (const auto& [name, bytes] : files)
            if (!committed.count(name)) fail("dev file regenerated but not committed: " + name);
        const auto h = hashes(files, "dev/");
        for (const auto& [p, sha] : man["dev"]["files"].asObject()) {
            auto it = h.find(p);
            if (it == h.end() || it->second != sha.asString()) fail("dev file sha256 differs from the manifest: " + p);
        }
        if (fx::setHash(h) != man["dev"]["set_sha256"].asString()) fail("dev set hash differs from the manifest");
        auto g1 = fx::generateV1("dev", defs, 1);
        if (!g1.ok() || g1.value().files != files) fail("dev split differs between 1 and 4 worker threads");
        std::printf("dev: %d of %zu committed files byte-identical, set %s\n", same, committed.size(), fx::setHash(h).c_str());
    }

    if (which == "test" || which == "all") {
        auto gt = fx::generateV1("test", defs, 4);
        if (!gt.ok()) {
            std::printf("FAIL test generation: %s %s\n", gt.error().code.c_str(), gt.error().message.c_str());
            return 1;
        }
        const fx::Generated& g = gt.value();
        const mg::Json& want = man["test"]["groups"];
        int groupsSame = 0;
        for (const auto& [name, paths] : g.groups) {
            const mg::Json& w = want[name];
            if (!w.isObject()) {
                fail("test group not in the manifest: " + name);
                continue;
            }
            if (w["files"].asInt() != static_cast<std::int64_t>(paths.size()) || w["sha256"].asString() != groupHash(g, paths))
                fail("test group differs from the manifest: " + name);
            else
                ++groupsSame;
        }
        for (const auto& [name, w] : want.asObject())
            if (!g.groups.count(name)) fail("test group missing: " + name);
        const std::string set = fx::setHash(hashes(g.files, ""));
        if (set != man["test"]["set_sha256"].asString()) fail("test set hash differs from the manifest");
        // planted: one flipped byte in a copy of a generated file must change its group's hash
        fx::Generated planted = g;
        const auto& [gname, gpaths] = *planted.groups.begin();
        std::string& bytes = planted.files.at(gpaths.front());
        bytes[bytes.size() / 2] = static_cast<char>(bytes[bytes.size() / 2] ^ 1);
        if (groupHash(planted, gpaths) == want[gname]["sha256"].asString()) fail("planted byte change not detected in group " + gname);
        std::printf("test: %d of %zu groups equal, %zu files, set %s\n", groupsSame, want.asObject().size(), g.files.size(), set.c_str());
    }

    if (failures) {
        std::printf("r7_theory_fixtures_v1_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r7_theory_fixtures_v1_check: OK\n");
    return 0;
}
