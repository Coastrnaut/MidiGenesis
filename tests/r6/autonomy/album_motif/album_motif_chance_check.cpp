// MG-703 (R6-099) core.r6_album_motif_chance: every coverage figure stands beside a chance band. (1) Band rule on
// hand-built rates: {0.5, 0.5} -> upper count 2, {0.1 x 4} -> 2, {} -> 0, {1, 1, 1} -> 3. (2) An album of the frozen
// plan item 004 songs main-01..main-04 that never used the five-note test motif: songs with a use <= band upper count, verdict
// within_chance, chance rate and mean present per song, identical on rerun (1,000 draws, default seed). (3) The same
// songs each with the motif planted twice: verdict above_chance. (4) A song with a single pitched note has no interval
// pool: chance rate null and the song is not counted in the band. (5) The 4 songs x 2 motifs map takes under 60 s.
// Usage: album_motif_chance_check <tests/fixtures>
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "album_motif_fixture.h"
#include "midigenesis/analysis/album_motif_map.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

MG_TEST_MAIN_ARGS(album_motif_chance_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_motif_chance_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path fixtures = argv[1];

    // (1) band rule
    CHECK(poissonBinomialUpper({0.5, 0.5}, 0.95) == 2);
    CHECK(poissonBinomialUpper({0.1, 0.1, 0.1, 0.1}, 0.95) == 2);  // P(X<=1) = 0.9477 < 0.95
    CHECK(poissonBinomialUpper({}, 0.95) == 0);
    CHECK(poissonBinomialUpper({1.0, 1.0, 1.0}, 0.95) == 3);
    CHECK(poissonBinomialUpper({0.0, 0.0}, 0.95) == 0);

    std::vector<Composition> songs;
    for (const char* n : {"main-01", "main-02", "main-03", "main-04"}) {
        auto c = motiffix::compileSong(fixtures / "r6/main/songs" / (std::string(n) + ".mgl"));
        CHECK_MSG(c.has_value(), n);
        songs.push_back(std::move(*c));
    }
    const int ppq = songs[0].timeMap.ppq();
    const std::vector<AlbumMotifInput> motifs = {{"HOOK", motiffix::motifNotes(ppq)},
                                                 {"TURN", motiffix::motifNotes(ppq, {67, 66, 69, 71, 64}, {1, 1, 2, 2, 4})}};

    // (2) unrelated songs
    std::vector<AlbumSongInput> in;
    const char* ids[] = {"a", "b", "c", "d"};
    for (std::size_t i = 0; i < songs.size(); ++i) in.push_back({ids[i], &songs[i]});
    const auto t0 = std::chrono::steady_clock::now();
    auto r = albumMotifMap(in, motifs);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK_MSG(r.ok(), r.ok() ? "" : r.error().message);
    std::printf("unrelated album: %.1f s for 4 songs x 2 motifs x 1000 draws\n", secs);
    CHECK_MSG(secs < 60.0, "map took " + std::to_string(secs) + " s");  // (5)
    for (const auto& m : r->motifs) {
        CHECK(m.status == "searched" && m.coverage.songsSearched == 4);
        std::printf("%s: %zu of 4 songs with a use, expected %.3f, band upper %zu, %s\n", m.name.c_str(), m.coverage.songsWithUse,
                    m.coverage.expectedCount, m.coverage.bandUpperCount, m.coverage.verdict.c_str());
        CHECK_MSG(m.coverage.songsWithUse <= m.coverage.bandUpperCount, m.name);
        CHECK_MSG(m.coverage.verdict == "within_chance", m.name);
        for (const auto& c : m.cells) CHECK(c.chanceRate.has_value() && c.chanceMean.has_value() && *c.chanceRate >= 0.0 && *c.chanceRate <= 1.0);
    }
    CHECK(albumMotifMapJson(r.value()).dump() == albumMotifMapJson(albumMotifMap(in, motifs).value()).dump());

    // (3) the same songs with HOOK planted twice each (far after their music, on a new track)
    std::vector<Composition> planted = songs;
    for (auto& c : planted) {
        const int bars = static_cast<int>(c.endTick() / c.timeMap.barToTick(1)) + 2;
        motiffix::plant(c, "plant", motiffix::motifNotes(ppq), bars);
        motiffix::plant(c, "plant", motiffix::motifNotes(ppq, {62, 66, 64, 69, 67}), bars + 4);
    }
    std::vector<AlbumSongInput> pin;
    for (std::size_t i = 0; i < planted.size(); ++i) pin.push_back({ids[i], &planted[i]});
    auto rp = albumMotifMap(pin, {motifs[0]});
    CHECK(rp.ok());
    const auto& pc = rp->motifs[0].coverage;
    std::printf("planted album: %zu of 4, band upper %zu, %s\n", pc.songsWithUse, pc.bandUpperCount, pc.verdict.c_str());
    CHECK(pc.songsWithUse == 4);
    CHECK(pc.verdict == "above_chance");

    // (4) no interval pool
    Composition lonely;
    {
        Track t;
        t.id = 1;
        t.name = "solo";
        t.role = TrackRole::Lead;
        t.channel = 0;
        Note n;
        n.start = 0;
        n.duration = 480;
        n.pitch = 60;
        t.notes.push_back(n);
        lonely.tracks.push_back(t);
    }
    auto rl = albumMotifMap({{"lonely", &lonely}, {"a", &songs[0]}}, {motifs[0]}, AlbumMotifOptions{100});
    CHECK(rl.ok());
    CHECK(!rl->motifs[0].cells[0].chanceRate.has_value());
    CHECK(rl->motifs[0].coverage.songsSearched == 1);
    CHECK(albumMotifMapJson(rl.value())["motifs"].asArray()[0]["cells"].asArray()[0]["chance_rate"].isNull());

    std::printf("album_motif_chance_check: OK\n");
    return 0;
}
