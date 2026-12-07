// MG-926 (Round 7, G5a) core.r7_theory_fixtures_check: the C++ port of validity.py `theory check`, `write-manifest` and
// `check-definitions`.
//  - check (no regeneration) passes on the committed tree;
//  - planted: one flipped byte in a copy of a committed .mid gives exactly validity.py's reason
//    "fixture file changed: dev/<name>";
//  - the seven planted defects of the check self test and the three of the definitions self test are each reported;
//  - the frozen definitions pass;
//  - write-manifest regenerates both splits and gives manifest.json and the 1,605 dev files byte-identical to the tree.
// Inputs: only the committed fixtures, manifest and frozen definitions, and in-memory planted copies; never a
// registered evaluation input or out/r6-holdout.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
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

void fail(const std::string& what) {
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void expectNone(const char* what, const std::vector<std::string>& probs) {
    for (std::size_t i = 0; i < probs.size() && i < 10; ++i) std::printf("  %s: %s\n", what, probs[i].c_str());
    if (!probs.empty()) fail(std::string(what) + ": " + std::to_string(probs.size()) + " problem(s)");
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_theory_fixtures_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r7_theory_fixtures_check <repository root> [--no-write-manifest]\n");
        return 2;
    }
    const fs::path repo = argv[1];
    const bool writeManifest = !(argc > 2 && std::string(argv[2]) == "--no-write-manifest");
    const fs::path fixtures = repo / fx::kV1FixturesDir;
    fx::FileMap dev;
    for (const auto& e : fs::directory_iterator(fixtures / "dev")) dev[e.path().filename().string()] = readFile(e.path());
    const std::string manifestBytes = readFile(fixtures / "manifest.json");
    const mg::Json manifest = mg::Json::parse(manifestBytes).value();
    const std::string definitions = readFile(repo / "docs/lab/engineering/rounds/round6/contracts/theory-definitions.md");
    const std::string defs = mg::sha256Hex(definitions);

    expectNone("check (committed tree)", fx::checkV1(dev, manifest, defs, false, 4));

    fx::FileMap planted = dev;
    std::string name;
    for (auto& [n, b] : planted)
        if (n.size() > 4 && n.compare(n.size() - 4, 4, ".mid") == 0) {
            b[b.size() / 2] = static_cast<char>(b[b.size() / 2] ^ 1);
            name = n;
            break;
        }
    const auto got = fx::checkV1(planted, manifest, defs, false, 4);
    if (std::find(got.begin(), got.end(), "fixture file changed: dev/" + name) == got.end())
        fail("planted byte change in " + name + " not reported with validity.py's reason");
    else
        std::printf("planted: fixture file changed: dev/%s\n", name.c_str());

    expectNone("check self-test", fx::selfTestCheck(dev, manifest, defs));
    const std::string manifestDefs = manifest["definitions"]["sha256"].asString();
    expectNone("definitions", fx::definitionsProblems(definitions, manifestDefs, defs));
    expectNone("definitions self-test", fx::selfTestDefinitions(definitions, manifestDefs));

    if (writeManifest) {
        auto wm = fx::writeManifestV1(manifest, defs, 4);
        if (!wm.ok()) {
            fail("write-manifest: " + wm.error().code + " " + wm.error().message.substr(0, 400));
        } else {
            if (wm.value().at("manifest.json") != manifestBytes) fail("write-manifest: manifest.json differs from the committed manifest");
            int same = 0;
            for (const auto& [n, b] : dev) {
                auto it = wm.value().find("dev/" + n);
                if (it == wm.value().end() || it->second != b) fail("write-manifest: dev/" + n + " differs");
                else ++same;
            }
            if (wm.value().size() != dev.size() + 1) fail("write-manifest: file count differs");
            std::printf("write-manifest: manifest and %d of %zu dev files byte-identical\n", same, dev.size());
        }
    }
    if (failures) {
        std::printf("r7_theory_fixtures_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r7_theory_fixtures_check: OK\n");
    return 0;
}
