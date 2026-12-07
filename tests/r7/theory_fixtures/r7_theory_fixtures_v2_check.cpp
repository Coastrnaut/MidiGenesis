// MG-925 (Round 7, G5a) core.r7_theory_fixtures_v2: the C++ port of validity.py build_v2 (MG-874 relabel, amendments
// A1 and A2, the new passages and the version 2 manifest) regenerates tests/r6/theory/fixtures-v2 byte for byte.
//  - every committed file (316 dev files and manifest.json) equals its regeneration, and nothing extra is produced;
//  - two runs give the same bytes;
//  - planted: one digit of an expected finding's tick changed in a copy of a relabelled version 1 label changes the
//    output (the comparison is live).
// Inputs: only the committed version 1 dev fixtures, the version 2 definitions and amendment files (for their sha256)
// and the committed version 2 set; never a registered evaluation input or out/r6-holdout.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "mg_test_main.h"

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

fx::FileMap readTree(const fs::path& root) {
    fx::FileMap m;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file()) m[fs::relative(e.path(), root).generic_string()] = readFile(e.path());
    return m;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_theory_fixtures_v2_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r7_theory_fixtures_v2_check <repository root>\n");
        return 2;
    }
    const fs::path repo = argv[1];
    fx::V2Inputs in;
    for (const auto& e : fs::directory_iterator(repo / fx::kV1FixturesDir / "dev"))
        in.v1Dev[e.path().filename().string()] = readFile(e.path());
    in.definitionsV2Sha256 = mg::sha256Hex(readFile(repo / fx::kV2DefinitionsPath));
    in.amendment1Sha256 = mg::sha256Hex(readFile(repo / fx::kV2Amendment1Path));
    in.amendment2Sha256 = mg::sha256Hex(readFile(repo / fx::kV2Amendment2Path));

    auto gen = fx::generateV2(in);
    if (!gen.ok()) {
        std::printf("FAIL generateV2: %s %s\n", gen.error().code.c_str(), gen.error().message.c_str());
        return 1;
    }
    const fx::FileMap& files = gen.value();
    const fx::FileMap committed = readTree(repo / "tests/r6/theory/fixtures-v2");
    int same = 0;
    for (const auto& [name, bytes] : committed) {
        auto it = files.find(name);
        if (it == files.end()) fail("not regenerated: " + name);
        else if (it->second != bytes) fail("differs from its regeneration: " + name);
        else ++same;
    }
    for (const auto& [name, bytes] : files)
        if (!committed.count(name)) fail("regenerated but not committed: " + name);

    auto again = fx::generateV2(in);
    if (!again.ok() || again.value() != files) fail("two runs differ");

    // planted: change one digit of the first "tick": value in the first relabelled label that has an expected finding
    fx::V2Inputs planted = in;
    bool plantedOne = false;
    for (auto& [name, bytes] : planted.v1Dev) {
        if (name.rfind("we-", 0) != 0 || name.find(".label.json") == std::string::npos) continue;
        const auto at = bytes.find("\"tick\":");
        if (at == std::string::npos) continue;
        std::size_t d = at + 7;
        while (d + 1 < bytes.size() && bytes[d + 1] >= '0' && bytes[d + 1] <= '9') ++d;
        bytes[d] = bytes[d] == '9' ? '8' : static_cast<char>(bytes[d] + 1);
        plantedOne = true;
        break;
    }
    auto p = fx::generateV2(planted);
    if (!plantedOne) fail("no label to plant a change in");
    else if (p.ok() && p.value() == files) fail("planted change not detected");

    std::printf("v2: %d of %zu committed files byte-identical, %zu regenerated\n", same, committed.size(), files.size());
    if (failures) {
        std::printf("r7_theory_fixtures_v2_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r7_theory_fixtures_v2_check: OK\n");
    return 0;
}
