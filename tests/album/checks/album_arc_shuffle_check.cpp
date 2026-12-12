// MG-695 (R6-056) core.r6_album_arc_shuffle: the arc report shows the observed order against the shuffle baseline of a
// chosen order profile. Hand-built readings of 6 tracks (distinct energies more than the margin apart, distinct tempos,
// keys and forms): for classic-v1 the lowest and the highest score are each reached by at most 1% of the 720 orders,
// the best order scores percentile >= 99 and the worst <= 1 (SC-002); rise-v1 and arch-v1 rank their best order above
// their worst. With no profile the baseline reports "no profile chosen" and runs no arc test. A 10-track album is
// sampled (10,000 seeded orders) and identical on rerun. The profile is stored in the album (order_profile, written
// only when set), survives AlbumService commit and reopen and is named in the export manifest; an arc_template of
// rise-v1 checks the album with the rule rise-v1_order and sequences it in rising order. Unknown names are refused.
// Usage: album_arc_shuffle_check <tests/fixtures>.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <numeric>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::album;
namespace fs = std::filesystem;

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

const char* kKeys[] = {"C major", "G major", "D major", "A major", "E major", "F major", "Bb major", "Eb major", "A minor", "E minor"};

// n tracks with the given energies (input order); the given tempos or 159 - 7 i; keys and forms distinct.
std::pair<Album, std::vector<TrackReadings>> build(const std::vector<double>& energies, const std::vector<int>& tempos = {}) {
    Album a;
    a.title = "Arc shuffle";
    for (std::size_t k = 0; k < 6; ++k) a.bible.keys.push_back(kKeys[k]);
    std::vector<TrackReadings> r;
    for (std::size_t i = 0; i < energies.size(); ++i) {
        album::Track t;
        t.id = "t" + std::to_string(i + 1);
        t.title = "Track " + std::to_string(i + 1);
        t.key = kKeys[i % 6];
        t.tempo = i < tempos.size() ? tempos[i] : 159 - 7 * static_cast<int>(i);
        t.energy = energies[i];
        a.tracks.push_back(t);
        TrackReadings x;
        x.trackId = t.id;
        x.energy = energies[i];
        x.tempo = t.tempo;
        x.key = t.key;
        x.form = "intro-verse-" + std::to_string(i);
        r.push_back(x);
    }
    return {a, r};
}

std::pair<Album, std::vector<TrackReadings>> reorder(const Album& a, const std::vector<TrackReadings>& r, const std::vector<std::size_t>& perm) {
    Album b = a;
    std::vector<TrackReadings> s;
    b.tracks.clear();
    for (auto i : perm) {
        b.tracks.push_back(a.tracks[i]);
        s.push_back(r[i]);
    }
    return {b, s};
}

struct Extremes {
    std::vector<std::size_t> best, worst;
    std::size_t bestScore = 0, worstScore = 0, bestCount = 0, worstCount = 0, orders = 0;
};

Extremes extremes(const std::string& profile, const std::vector<TrackReadings>& r, double margin) {
    Extremes e;
    std::vector<std::size_t> perm(r.size());
    std::iota(perm.begin(), perm.end(), std::size_t{0});
    bool first = true;
    do {
        std::vector<TrackReadings> s;
        for (auto i : perm) s.push_back(r[i]);
        const std::size_t sc = *orderProfileScore(profile, s, margin);
        ++e.orders;
        if (first || sc < e.bestScore) { e.bestScore = sc; e.best = perm; e.bestCount = 0; }
        if (first || sc > e.worstScore) { e.worstScore = sc; e.worst = perm; e.worstCount = 0; }
        if (sc == e.bestScore) ++e.bestCount;
        if (sc == e.worstScore) ++e.worstCount;
        first = false;
    } while (std::next_permutation(perm.begin(), perm.end()));
    return e;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_arc_shuffle_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_arc_shuffle_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    CHECK(orderProfiles().size() >= 3 && isOrderProfile("classic-v1") && isOrderProfile("rise-v1") && isOrderProfile("arch-v1"));
    CHECK(!isOrderProfile("bogus") && !orderProfileScore("bogus", {}, 0.05));

    const auto [album6, readings6] = build({0.95, 0.15, 0.75, 0.35, 0.55, 0.25});
    // classic-v1 readings for SC-002: two energies within the margin and these tempos leave the lowest score (0) to 6
    // orders and the highest (7) to 2 orders of 720 (distinct energies 0.1 apart cannot: the extremes tie more widely).
    const auto [classic6, classicReadings6] = build({0.48, 0.48, 0.36, 0.44, 0.77, 0.68}, {110, 96, 131, 103, 124, 117});
    // Hand-checked scores.
    {
        const auto [desc, dr] = reorder(album6, readings6, {0, 2, 4, 3, 5, 1});  // 0.95 0.75 0.55 0.35 0.25 0.15
        CHECK(*orderProfileScore("rise-v1", dr, 0.05) == 5);
        CHECK(*orderProfileScore("arch-v1", dr, 0.05) == 1);  // peak first: no rise after it, plus 1 for the edge
        const auto [asc, ar] = reorder(album6, readings6, {1, 5, 3, 4, 2, 0});
        CHECK(*orderProfileScore("rise-v1", ar, 0.05) == 0 && *orderProfileScore("arch-v1", ar, 0.05) == 1);
        const auto [arch, xr] = reorder(album6, readings6, {1, 3, 0, 2, 4, 5});  // 0.15 0.35 0.95 0.75 0.55 0.25
        CHECK(*orderProfileScore("arch-v1", xr, 0.05) == 0 && *orderProfileScore("rise-v1", xr, 0.05) == 3);
        // classic-v1 equals the order-dependent violations of the MG-629 check.
        CHECK(*orderProfileScore("classic-v1", xr, 0.05) == checkArc(arch, xr).violations);
        CHECK(*orderProfileScore("classic-v1", dr, 0.05) == checkArc(desc, dr).violations);
    }

    // No profile chosen.
    {
        auto none = arcBaseline(album6, readings6);
        CHECK(none.ok() && !none->scored && none->orders == 0);
        const Json j = arcBaselineToJson(none.value());
        CHECK(j["outcome"].asString() == "no_profile" && j["statement"].asString() == "no profile chosen" && j["orders"].asInt() == 0);
        CHECK(arcBaseline(album6, readings6, std::string("bogus")).error().code == "ws.album.order_profile");
        CHECK(arcBaseline(album6, {}).error().code == "ws.album.metrics");
    }

    for (const std::string profile : {"classic-v1", "rise-v1", "arch-v1"}) {
        const bool classic = profile == "classic-v1";
        const Album& base = classic ? classic6 : album6;
        const std::vector<TrackReadings>& baseReadings = classic ? classicReadings6 : readings6;
        const Extremes e = extremes(profile, baseReadings, base.margin);
        CHECK(e.orders == 720);
        const auto [bestAlbum, bestReadings] = reorder(base, baseReadings, e.best);
        const auto [worstAlbum, worstReadings] = reorder(base, baseReadings, e.worst);
        auto best = arcBaseline(bestAlbum, bestReadings, profile);
        auto worst = arcBaseline(worstAlbum, worstReadings, profile);
        CHECK(best.ok() && worst.ok() && best->scored && best->method == "exhaustive" && best->orders == 720);
        std::size_t total = 0;
        for (const auto& [score, count] : best->distribution) total += count;
        CHECK(total == 720 && best->distribution == worst->distribution);
        CHECK(best->observedScore == e.bestScore && best->bestScore == e.bestScore && best->worstScore == e.worstScore);
        CHECK(worst->observedScore == e.worstScore && best->distribution.at(e.bestScore) == e.bestCount);
        std::printf("%-10s best score %zu (%zu orders) percentile %.2f; worst score %zu (%zu orders) percentile %.2f\n", profile.c_str(),
                    e.bestScore, e.bestCount, best->percentile, e.worstScore, e.worstCount, worst->percentile);
        CHECK(best->percentile > worst->percentile);
        if (profile == "classic-v1") {
            CHECK_MSG(e.bestCount * 100 <= 720 && e.worstCount * 100 <= 720, "classic-v1 extremes reached by more than 1% of orders");
            CHECK(best->percentile >= 99.0 && worst->percentile <= 1.0);
        }
        const Json j = arcBaselineToJson(best.value());
        CHECK(j["profile"].asString() == profile && !j["rule"].asString().empty() && j["method"].asString() == "exhaustive");
        CHECK(j.contains("distribution") && j.contains("percentile") && j.contains("seed") && j["outcome"].asString() == "scored");
        // The stored choice is used when no argument is given; the argument wins over it.
        Album stored = bestAlbum;
        stored.orderProfile = profile;
        auto viaAlbum = arcBaseline(stored, bestReadings);
        CHECK(viaAlbum.ok() && arcBaselineToJson(viaAlbum.value()).dump() == j.dump());
        auto overridden = arcBaseline(stored, bestReadings, std::string(profile == "rise-v1" ? "arch-v1" : "rise-v1"));
        CHECK(overridden.ok() && overridden->profile != profile);
    }

    // 10 tracks: sampled, deterministic.
    {
        const auto [a10, r10] = build({0.9, 0.1, 0.8, 0.2, 0.7, 0.3, 0.6, 0.4, 0.5, 0.65});
        auto s1 = arcBaseline(a10, r10, std::string("classic-v1"));
        auto s2 = arcBaseline(a10, r10, std::string("classic-v1"));
        CHECK(s1.ok() && s2.ok() && s1->method == "sampled" && s1->orders == 10000 && s1->seed == kArcBaselineSeed);
        CHECK(arcBaselineToJson(s1.value()).dump() == arcBaselineToJson(s2.value()).dump());
        auto s3 = arcBaseline(a10, r10, std::string("classic-v1"), 7);
        CHECK(s3.ok() && s3->seed == 7 && s3->orders == 10000);
        std::printf("10 tracks: sampled %zu orders, observed classic-v1 score %zu at percentile %.2f\n", s1->orders, s1->observedScore,
                    s1->percentile);
    }

    // Stored choice: validation, JSON, canonical bytes.
    auto fixture = albumFromJson(Json::parse(readFile(fixtures / "album" / "album.json")).value());
    CHECK(fixture.ok());
    const std::string before = canonicalAlbum(fixture.value());
    CHECK(before.find("order_profile") == std::string::npos);
    {
        Album x = fixture.value();
        x.orderProfile = "arch-v1";
        CHECK(validateAlbum(x).ok());
        const std::string bytes = canonicalAlbum(x);
        CHECK(bytes.find("\"order_profile\":\"arch-v1\"") != std::string::npos);
        auto back = albumFromJson(Json::parse(bytes).value());
        CHECK(back.ok() && back->orderProfile == std::optional<std::string>("arch-v1") && back.value() == x);
        x.orderProfile.reset();
        CHECK(canonicalAlbum(x) == before);
        x.orderProfile = "bogus";
        CHECK(validateAlbum(x).error().code == "ws.album.order_profile");
        Json j = albumToJson(fixture.value());
        j["order_profile"] = "bogus";
        CHECK(albumFromJson(j).error().code == "ws.album.order_profile");
        j["order_profile"] = 3;
        CHECK(albumFromJson(j).error().code == "ws.album.field");
        Json t = albumToJson(fixture.value());
        t["arc_template"] = "bogus";
        CHECK(albumFromJson(t).error().code == "ws.album.field");
        t["arc_template"] = "rise-v1";
        CHECK(albumFromJson(t).ok());
    }

    // Persistence through the album service.
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "Arc shuffle");
        CHECK(svc.ok());
        ws::AlbumService alb(svc.value());
        Album x = fixture.value();
        x.orderProfile = "rise-v1";
        auto r1 = alb.commit(x, "", "choose rise-v1", ws::Actor::user());
        CHECK_MSG(r1.ok(), r1.ok() ? "" : r1.error().code);
        auto reopened = ws::WorkspaceService::open(store);
        CHECK(reopened.ok());
        ws::AlbumService again(reopened.value());
        auto h = again.head();
        CHECK(h.ok() && h->has_value() && h.value()->album.orderProfile == std::optional<std::string>("rise-v1"));
        CHECK(canonicalAlbum(h.value()->album) == canonicalAlbum(x));
    }

    // arc_template rise-v1: the check uses rise-v1_order; sequencing yields the rising order.
    {
        Album x = album6;
        x.arcTemplate = "rise-v1";
        CHECK(validateAlbum(x).ok());
        ArcReport rep = checkArc(x, readings6);
        CHECK(rep.rules.size() == 3 && rep.rules[0].id == "rise-v1_order" && rep.rules[1].id == "tempo_in_band" && rep.rules[2].id == "key_in_set");
        CHECK(rep.violations == *orderProfileScore("rise-v1", readings6, x.margin));
        SequenceResult s = sequenceAlbum(x, readings6);
        CHECK(s.report.violations == 0 && s.order == (std::vector<std::size_t>{1, 5, 3, 4, 2, 0}));
        // classic-v1 albums keep the eight classic rules.
        CHECK(checkArc(album6, readings6).rules.size() == 8);
    }

    // The export manifest names the stored profile.
    {
        const fs::path songs = fixtures / "r6" / "main" / "songs";
        std::vector<ExportTrackInput> inputs;
        Album x;
        x.title = "Manifest";
        x.bible.keys = {"C major"};
        x.orderProfile = "arch-v1";
        for (const char* name : {"main-01", "main-02"}) {
            auto doc = mgl::parseAny(readFile(songs / (std::string(name) + ".mgl")));
            CHECK(doc.ok());
            mgl::CompileOptions o;
            o.seed = 20261203;
            auto c = mgl::compile(*doc.document, o);
            CHECK(c.ok());
            album::Track t;
            t.id = name;
            t.title = name;
            t.key = "C major";
            x.tracks.push_back(t);
            inputs.push_back({*c.composition, *doc.document, "rev_" + std::string(name)});
        }
        CHECK(validateAlbum(x).ok());
        std::vector<TrackReadings> rr;
        for (const auto& t : x.tracks) rr.push_back(plannedReadings(t));
        auto bundle = exportBundle(x, "a1-x", inputs, checkArc(x, rr));
        CHECK_MSG(bundle.ok(), bundle.ok() ? "" : bundle.error().code + ": " + bundle.error().message);
        CHECK(bundle->back().name == "manifest.json" && bundle->back().bytes.find("\"order_profile\"") != std::string::npos &&
              bundle->back().bytes.find("arch-v1") != std::string::npos);
    }
    std::printf("album_arc_shuffle_check: OK\n");
    return 0;
}
