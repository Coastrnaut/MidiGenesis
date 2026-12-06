// MG-743 (R6-219) core.r6_simrepr_deterministic: (1) the whole-song sets of the 24 frozen R6-004 songs in the three
// representations and the pairwise comparisons of main-01..main-04 are produced twice, byte-identical, and equal to
// golden/simrepr-songs.json; every JSON names representation, n, unit and version mg-743/1. (2) The pre-existing MG-270
// batch diversity report of main-01..main-06 (voices top and all, default options) is unchanged: serialised here and
// compared with golden/diversity-mg270.json, written from the build before this feature.
// Usage: simrepr_deterministic_check <tests/fixtures> <tests/r6/autonomy/similarity_repr> [--write].
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/diversity.h"
#include "midigenesis/analysis/similarity_representations.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

constexpr std::uint64_t kCompileSeed = 20261203;

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::optional<Composition> compileSong(const fs::path& p) {
    auto r = mgl::parseAny(readFile(p));
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = kCompileSeed;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

std::string songsReport(const std::vector<NamedComposition>& songs) {
    const std::vector<SimRepr> reprs = {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset};
    Json out = Json::object();
    out["version"] = kSimilarityReprVersion;
    Json sets = Json::array();
    std::vector<std::vector<ReprSet>> all;
    for (const auto& [name, c] : songs) {
        std::vector<ReprSet> row;
        for (SimRepr r : reprs) {
            auto s = representation(c, r);
            Json j = s.ok() ? reprSetJson(s.value()) : Json(s.error().code);
            j["song"] = name;
            sets.push(std::move(j));
            row.push_back(s.ok() ? s.value() : ReprSet{});
        }
        all.push_back(std::move(row));
    }
    out["sets"] = std::move(sets);
    Json pairs = Json::array();
    for (std::size_t a = 0; a < 4 && a < songs.size(); ++a)
        for (std::size_t b = a + 1; b < 4 && b < songs.size(); ++b)
            for (std::size_t k = 0; k < reprs.size(); ++k) {
                auto c = compareRepresentations(all[a][k], all[b][k]);
                Json j = c.ok() ? reprComparisonJson(c.value()) : Json(c.error().code);
                j["a"] = songs[a].first;
                j["b"] = songs[b].first;
                pairs.push(std::move(j));
            }
    out["pairs"] = std::move(pairs);
    return out.dump(1) + "\n";
}

Json batchJson(const BatchDiversityReport& r) {
    Json j = Json::object();
    Json items = Json::array();
    for (const auto& it : r.items) {
        Json e = Json::object();
        e["name"] = it.name;
        e["has_fingerprint"] = it.hasFingerprint;
        e["units"] = static_cast<std::int64_t>(it.units);
        e["nearest"] = it.nearest;
        e["nearest_distance"] = it.nearestDistance;
        e["duplicate_of"] = it.duplicateOf;
        e["reference_known"] = it.referenceKnown;
        e["nearest_reference"] = it.nearestReference;
        e["nearest_reference_distance"] = it.nearestReferenceDistance;
        items.push(std::move(e));
    }
    j["items"] = std::move(items);
    Json sim = Json::array();
    for (const auto& row : r.similarity) {
        Json jr = Json::array();
        for (double v : row) jr.push(Json(v));
        sim.push(std::move(jr));
    }
    j["similarity"] = std::move(sim);
    j["duplicate_rate_known"] = r.duplicateRateKnown;
    j["duplicate_rate"] = r.duplicateRate;
    j["nearest_known"] = r.nearestKnown;
    j["mean_nearest_distance"] = r.meanNearestDistance;
    j["min_nearest_distance"] = r.minNearestDistance;
    j["coverage_known"] = r.coverageKnown;
    j["coverage"] = r.coverage;
    j["references_with_fingerprint"] = static_cast<std::int64_t>(r.referencesWithFingerprint);
    j["disclaimer"] = r.disclaimer;
    return j;
}

std::optional<std::string> diversityReport(const std::vector<NamedComposition>& songs) {
    std::vector<NamedComposition> batch(songs.begin(), songs.begin() + 6);
    std::vector<ReferencePiece> refs;
    refs.push_back({songs[6].first, "project:fixture:" + songs[6].first, songs[6].second});
    Json out = Json::object();
    for (FingerprintVoices v : {FingerprintVoices::Top, FingerprintVoices::All}) {
        DiversityOptions o;
        o.voices = v;
        auto r = analyzeBatchDiversity(batch, refs, o);
        if (!r.ok()) return std::nullopt;
        out[fingerprintVoicesName(v)] = batchJson(r.value());
    }
    return out.dump(1) + "\n";
}

}  // namespace

MG_TEST_MAIN_ARGS(simrepr_deterministic_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: simrepr_deterministic_check <tests/fixtures> <similarity_repr dir> [--write]\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const fs::path dir = argv[2];
    const bool write = argc > 3 && std::strcmp(argv[3], "--write") == 0;
    std::vector<NamedComposition> songs;
    for (int i = 1; i <= 24; ++i) {
        char name[16];
        std::snprintf(name, sizeof name, "main-%02d", i);
        auto c = compileSong(fixtures / "r6" / "main" / "songs" / (std::string(name) + ".mgl"));
        CHECK_MSG(c.has_value(), name);
        songs.emplace_back(name, *c);
    }

    const std::string r1 = songsReport(songs);
    const std::string r2 = songsReport(songs);
    CHECK(r1 == r2);
    const auto d1 = diversityReport(songs);
    CHECK(d1.has_value());
    CHECK(*d1 == *diversityReport(songs));
    // Naming fields present on every entry.
    {
        auto j = Json::parse(r1);
        CHECK(j.ok());
        for (const char* key : {"sets", "pairs"})
            for (const auto& e : j.value()[key].asArray())
                CHECK(e.contains("representation") && e.contains("n") && e.contains("unit") && e["version"].asString() == "mg-743/1");
    }
    const fs::path gSongs = dir / "golden" / "simrepr-songs.json";
    const fs::path gDiv = dir / "golden" / "diversity-mg270.json";
    if (write) {
        fs::create_directories(dir / "golden");
        std::ofstream(gSongs, std::ios::binary) << r1;
        if (!fs::exists(gDiv)) std::ofstream(gDiv, std::ios::binary) << *d1;  // the MG-270 golden is written once, pre-feature
        std::printf("written %s\n", gSongs.string().c_str());
    }
    CHECK_MSG(readFile(gSongs) == r1, "simrepr-songs.json differs from the produced report (rerun with --write only on an intended, versioned change)");
    CHECK_MSG(readFile(gDiv) == *d1, "the MG-270 batch diversity report changed");
    std::printf("songs: %zu, report bytes %zu, MG-270 report bytes %zu\n", songs.size(), r1.size(), d1->size());
    std::printf("simrepr_deterministic_check: OK\n");
    return 0;
}
