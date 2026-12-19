// MG-1879 album.hook_links: hook links between album tracks (specs/1879-mg-1879-album-researcher-create). Songs are one
// melody track of quarter notes (4/4, 480 ticks a beat). Song 1 states a six-note hook twice; song 3 quotes it once,
// a fourth higher; song 2 shares nothing. Cases: the planted link (track 1 -> track 3, prime, both bars); the album
// with no quote (no link); an inverted quote (form inverted); the hook as a bible motif (held out, no link); a missing
// song (not measured); byte-identical JSON.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_hook_links.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBeat = 480;
const std::vector<int> kHook = {60, 62, 64, 67, 65, 64};
const std::vector<int> kF1 = {72, 71, 74, 69, 76, 67, 70, 65, 73, 68, 75, 66};
const std::vector<int> kF1b = {50, 57, 48, 59, 52, 61};
const std::vector<int> kF2 = {55, 59, 52, 61, 57, 50, 63, 54, 58, 49, 60, 53};
const std::vector<int> kF3 = {77, 70, 79, 68, 74, 81, 66, 72, 64, 75, 62, 71};
const std::vector<int> kF4 = {64, 57, 66, 59, 68, 52, 70, 61, 56, 67, 60, 73};

std::vector<int> cat(std::initializer_list<std::vector<int>> parts) {
    std::vector<int> out;
    for (const auto& p : parts) out.insert(out.end(), p.begin(), p.end());
    return out;
}

std::vector<int> shift(const std::vector<int>& v, int by) {
    std::vector<int> out;
    for (int p : v) out.push_back(p + by);
    return out;
}

std::vector<int> invert(const std::vector<int>& v) {
    std::vector<int> out;
    for (int p : v) out.push_back(2 * v.front() - p);
    return out;
}

Composition song(const std::vector<int>& pitches) {
    Composition c;
    Track t;
    t.id = 1;
    t.name = "lead";
    StableId id = 100;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = id++;
        n.start = static_cast<Tick>(i) * kBeat;
        n.duration = kBeat;
        n.pitch = pitches[i];
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

int run() {
    const Composition s1 = song(cat({kHook, kF1, kHook, kF1b}));
    const Composition s2 = song(cat({kF2, kF3}));
    const Composition s3 = song(cat({std::vector<int>(kF4.begin(), kF4.begin() + 8), shift(kHook, 5), std::vector<int>(kF4.begin() + 8, kF4.end())}));
    const Composition s3none = song(kF4);
    const Composition s3inv = song(cat({std::vector<int>(kF4.begin(), kF4.begin() + 8), invert(shift(kHook, 5)), std::vector<int>(kF4.begin() + 8, kF4.end())}));

    // Planted link.
    const std::vector<AlbumSongInput> album = {{"t1", &s1}, {"t2", &s2}, {"t3", &s3}};
    const auto r = albumHookLinks(album, {});
    for (const auto& l : r.links)
        std::printf("link %s %s bars %d-%d -> %s %s bars %d-%d %s\n", l.from.song.c_str(), l.from.track.c_str(), l.from.barFirst, l.from.barLast,
                    l.to.song.c_str(), l.to.track.c_str(), l.to.barFirst, l.to.barLast, l.to.form.c_str());
    CHECK(r.songs.size() == 3 && r.songs[0].hooks >= 1);
    CHECK(r.links.size() == 1);
    const auto& l = r.links[0];
    CHECK(l.from.song == "t1" && l.from.track == "lead" && l.from.barFirst == 1 && l.from.barLast == 2);
    CHECK(l.to.song == "t3" && l.to.track == "lead" && l.to.barFirst == 3 && l.to.barLast == 4 && l.to.form == "prime");
    CHECK(r.hooks[static_cast<std::size_t>(l.hook)].statements == 2 && r.hooks[static_cast<std::size_t>(l.hook)].pitches == kHook);
    CHECK(l.chanceRate.has_value());

    // No quote: no link.
    const auto none = albumHookLinks({{"t1", &s1}, {"t2", &s2}, {"t3", &s3none}}, {});
    CHECK(none.links.empty());

    // Inverted quote.
    const auto inv = albumHookLinks({{"t1", &s1}, {"t2", &s2}, {"t3", &s3inv}}, {});
    CHECK(inv.links.size() == 1 && inv.links[0].to.song == "t3" && inv.links[0].to.form == "inverted");

    // The hook is a bible motif: held out.
    AlbumMotifInput bible{"bible hook", {}};
    for (const auto& n : s1.tracks[0].notes)
        if (n.start < 6 * kBeat) bible.notes.push_back(n);
    const auto held = albumHookLinks(album, {bible});
    CHECK(held.heldOut == 1 && held.links.empty());

    // A missing song is not measured and never a target.
    const auto missing = albumHookLinks({{"t1", &s1}, {"t2", nullptr}, {"t3", &s3}}, {});
    CHECK(!missing.songs[1].measured && missing.links.size() == 1 && missing.links[0].to.song == "t3");

    const std::string j = albumHookLinksJson(r).dump();
    CHECK(j == albumHookLinksJson(albumHookLinks(album, {})).dump());
    CHECK(j.find("\"schema\":\"mg.album.hook_links/1\"") != std::string::npos && j.find("not a quality judgement") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(album_hook_links_check) {
    const int rc = run();
    if (rc == 0) std::printf("album_hook_links_check: OK\n");
    return rc;
}
