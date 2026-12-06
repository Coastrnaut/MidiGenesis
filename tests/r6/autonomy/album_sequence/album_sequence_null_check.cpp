// MG-765 (R6-101) core.r6_album_sequence_exact_null: the permutation baseline (US2) on the frozen R6-004 songs
// (tests/fixtures/r6/main/songs, compiled at seed 1). Plan at every step: key free, seam bands tempo_ratio [0.9, 1.1]
// and key_distance_fifths [0, 1] (so orders differ).
// (1) 6 tracks: method exhaustive, exactly 720 orders, the distribution sums to 720, both percentiles in [0, 100],
//     byte-identical on rerun (SC-002).
// (2) 9 tracks: method sampled, 100,000 orders, seed 20261203 reported, distribution sums to 100,000, byte-identical on
//     rerun (SC-003); --seed changes the reported seed.
// (3) 0 and 1 measured tracks: nothing to order (0 and 1 orders), percentiles null, the statement present.
// (4) A track without a song version is listed as not measured and left out; the plan then no longer has one step per
//     adjacent pair of measured tracks, so the all-free default is used with its reason (plan_source default).
// Usage: album_sequence_null_check <tests/fixtures>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "album_sequence_fixture.h"
#include "midigenesis/analysis/album_sequence.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

std::size_t sumOf(const SeqReport& r) {
    std::size_t s = 0;
    for (const auto& [v, n] : r.distribution) s += n;
    return s;
}

bool inRange(const std::optional<double>& p) { return p && *p >= 0.0 && *p <= 100.0; }

}  // namespace

MG_TEST_MAIN_ARGS(album_sequence_null_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_sequence_null_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path songsDir = fs::path(argv[1]) / "r6" / "main" / "songs";
    std::vector<std::string> ids;
    std::vector<Composition> songs;
    for (int i = 1; i <= 9; ++i) {
        const std::string id = std::string("main-0") + std::to_string(i);
        auto c = seqfix::compileSong(songsDir / (id + ".mgl"));
        CHECK_MSG(c.has_value(), id);
        ids.push_back(id);
        songs.push_back(std::move(*c));
    }
    const std::map<std::string, std::pair<double, double>> seams = {{"tempo_ratio", {0.9, 1.1}}, {"key_distance_fifths", {0.0, 1.0}}};
    const auto tracks = [&](std::size_t n) {
        std::vector<SeqTrack> t;
        for (std::size_t i = 0; i < n; ++i) t.push_back({ids[i], &songs[i], std::nullopt});
        return t;
    };

    // (1) six tracks, exhaustive
    {
        const auto p = seqfix::plan(5, "free", {}, seams);
        SeqOptions o;
        o.planSource = "album";
        auto r = albumSequence(tracks(6), p, nullptr, o);
        CHECK_MSG(r.ok(), r.ok() ? "" : r.error().code + ": " + r.error().message);
        std::printf("6 tracks: %s, %zu orders, chosen %zu violations (%.4f), current %zu (%.4f), percentiles %.3f / %.3f, %zu distinct totals\n",
                    r->method.c_str(), r->orders, r->chosen.total(), r->chosen.seamDistance, r->current.total(),
                    r->current.seamDistance, r->chosen.percentile.value_or(-1), r->current.percentile.value_or(-1),
                    r->distribution.size());
        CHECK(r->method == "exhaustive" && r->orders == 720 && sumOf(r.value()) == 720 && !r->seed);
        CHECK(inRange(r->chosen.percentile) && inRange(r->current.percentile));
        CHECK(*r->chosen.percentile >= *r->current.percentile);
        CHECK(r->planSource == "album" && r->planReason.empty());
        CHECK(albumSequenceJson(r.value()).dump() == albumSequenceJson(albumSequence(tracks(6), p, nullptr, o).value()).dump());
    }
    // (2) nine tracks, sampled
    {
        const auto p = seqfix::plan(8, "free", {}, seams);
        auto r = albumSequence(tracks(9), p, nullptr, {});
        CHECK(r.ok());
        std::printf("9 tracks: %s, %zu orders, seed %llu, chosen %zu violations, percentiles %.3f / %.3f\n", r->method.c_str(),
                    r->orders, static_cast<unsigned long long>(r->seed.value_or(0)), r->chosen.total(),
                    r->chosen.percentile.value_or(-1), r->current.percentile.value_or(-1));
        CHECK(r->method == "sampled" && r->orders == 100000 && r->seed && *r->seed == 20261203 && sumOf(r.value()) == 100000);
        CHECK(inRange(r->chosen.percentile) && inRange(r->current.percentile));
        CHECK(r->chosen.total() <= r->current.total());
        CHECK(albumSequenceJson(r.value()).dump() == albumSequenceJson(albumSequence(tracks(9), p, nullptr, {}).value()).dump());
        SeqOptions o;
        o.seed = 7;
        auto s = albumSequence(tracks(9), p, nullptr, o);
        CHECK(s.ok() && s->seed && *s->seed == 7 && albumSequenceJson(s.value())["seed"].asInt() == 7);
    }
    // (3) nothing to order
    for (std::size_t n : {std::size_t(0), std::size_t(1)}) {
        auto r = albumSequence(tracks(n), seqfix::plan(n == 0 ? 0 : n - 1), nullptr, {});
        CHECK(r.ok());
        CHECK(r->nothingToOrder && r->orders == n && !r->chosen.percentile && !r->current.percentile && r->method == "none");
        const Json j = albumSequenceJson(r.value());
        CHECK(j["chosen"]["percentile"].isNull() && j["statement"].asString().find("Nothing to order") == 0);
    }
    // (4) a track without a song version
    {
        auto t = tracks(4);
        t.insert(t.begin() + 1, SeqTrack{"planned-only", nullptr, 0.5});
        auto r = albumSequence(t, seqfix::plan(4, "dominant"), nullptr, {});
        CHECK(r.ok());
        CHECK(r->notMeasured.size() == 1 && r->notMeasured[0] == "planned-only");
        CHECK(r->chosen.order.size() == 4 && r->orders == 24);
        CHECK_MSG(r->planSource == "default" && !r->planReason.empty(), r->planSource + " " + r->planReason);
        CHECK(r->distribution.size() == 1);  // all-free default: every order ties
        CHECK(r->current.order == std::vector<std::string>({"main-01", "main-02", "main-03", "main-04"}));
    }
    std::printf("album_sequence_null_check: OK\n");
    return 0;
}
