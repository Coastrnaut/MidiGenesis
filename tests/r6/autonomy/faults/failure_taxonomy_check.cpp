// MG-763 (R6-094) core.r6_auto_failure_taxonomy: the frozen failure taxonomy. The library's failureCodes() equals the
// table published in docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md row for row (code,
// family, meaning, location kind, repair target); there are 24 codes in four families; taxonomyHash() equals the
// pinned value of version mg-763/1; a planted rename of one code in a copy of the table changes its canonical hash
// (detected). A later code is an addition with a version bump and a new pin, never a rename.
//   mg_core_tests r6_auto_failure_taxonomy_check ROOT
// Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/autonomy_faults.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

using namespace mg;
using namespace mg::orch;
namespace fs = std::filesystem;

namespace {

// Pinned with version mg-763/1 (frozen before E29).
constexpr const char* kPinnedHash = "0efdc0a48f4fdcaf169293068cc9e685b4ce0ff5006d7dcfa16f8549528c72a4";

std::string trim(std::string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\r')) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && s[i] == ' ') ++i;
    return s.substr(i);
}

std::vector<FailureCode> tableFromDoc(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::vector<FailureCode> out;
    std::string line;
    bool inTable = false;
    while (std::getline(f, line)) {
        line = trim(line);
        if (line.rfind("| code |", 0) == 0) {
            inTable = true;
            continue;
        }
        if (!inTable) continue;
        if (line.rfind("|---", 0) == 0) continue;
        if (line.empty() || line[0] != '|') break;
        std::vector<std::string> cells;
        std::stringstream ss(line.substr(1));
        std::string cell;
        while (std::getline(ss, cell, '|')) cells.push_back(trim(cell));
        if (cells.size() < 5) continue;
        out.push_back(FailureCode{cells[0], cells[1], cells[2], cells[3], cells[4]});
    }
    return out;
}

std::string hashOf(const std::vector<FailureCode>& table) {
    Json codes = Json::array();
    for (const auto& c : table)
        codes.push(Json(JsonObject{{"code", Json(c.code)}, {"family", Json(c.family)}, {"meaning", Json(c.meaning)},
                                   {"location_kind", Json(c.locationKind)}, {"repair_target", Json(c.repairTarget)}}));
    return sha256Hex(Json(JsonObject{{"version", Json(kTaxonomyVersion)}, {"codes", std::move(codes)}}).dump());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_failure_taxonomy_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_failure_taxonomy_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto& lib = failureCodes();
    const auto doc = tableFromDoc(root / "docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md");
    CHECK(lib.size() == 24);
    if (doc.size() != lib.size()) std::fprintf(stderr, "doc rows %zu, library %zu\n", doc.size(), lib.size());
    CHECK(doc.size() == lib.size());
    for (std::size_t i = 0; i < lib.size(); ++i) {
        const auto& a = lib[i];
        const auto& b = doc[i];
        if (a.code != b.code || a.family != b.family || a.meaning != b.meaning || a.locationKind != b.locationKind || a.repairTarget != b.repairTarget)
            std::fprintf(stderr, "row %zu differs: library %s / doc %s\n", i, a.code.c_str(), b.code.c_str());
        CHECK(a.code == b.code && a.family == b.family && a.meaning == b.meaning && a.locationKind == b.locationKind &&
              a.repairTarget == b.repairTarget);
    }
    std::map<std::string, int> families;
    for (const auto& c : lib) ++families[c.family];
    CHECK(families["music"] == 10 && families["album"] == 4 && families["process"] == 9 && families["unclassified"] == 1);
    CHECK(std::string(kTaxonomyVersion) == "mg-763/1");
    const std::string h = taxonomyHash();
    CHECK(hashOf(lib) == h);
    CHECK(hashOf(doc) == h);
    if (h != kPinnedHash) std::fprintf(stderr, "taxonomy hash %s differs from the pin %s\n", h.c_str(), kPinnedHash);
    CHECK(h == kPinnedHash);
    // a planted rename (same meaning, new name) in a copy of the table is detected
    auto renamed = lib;
    renamed[5].code = "auto.music.chord_fitness";
    CHECK(hashOf(renamed) != kPinnedHash);
    auto remeant = lib;
    remeant[0].meaning += " (changed)";
    CHECK(hashOf(remeant) != kPinnedHash);
    // lookup and unknown codes
    CHECK(failureCode("auto.album.relation") && failureCode("auto.album.relation")->locationKind == "album_seam");
    CHECK(failureCode("auto.nope") == nullptr);
    std::printf("r6_auto_failure_taxonomy: OK codes=%zu version=%s hash=%s\n", lib.size(), kTaxonomyVersion, h.c_str());
    return 0;
}
