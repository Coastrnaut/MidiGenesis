// MG-2667 core.album_timbre_consistency: the graded timbre reading of an album against its declared palette, on planted
// compositions with known programs (synthetic notes, no copied music):
//  - three pitched parts all in the palette: exact 1, family 1, distance 0;
//  - four parts, one off palette and off family: exact 0.75 (1 - 1/4), family 0.75, distance 0.25;
//  - a same-family substitute (program 1 for palette program 0): exact drops by 1/parts, family stays 1;
//  - drums (channel 9) and parts without notes are never counted; a track with no pitched part has null values and is
//    left out of the means; a track without a song version is not measured;
//  - duplicate palette programs count once; empty palette: not_applicable; palette but nothing read: not_measured;
//  - false positive rate on 5 unrelated in-palette songs: the MG-695 palette check flags 0 of 5 and every exact is 1;
//    a sixth song with a planted off-palette part is the only flagged track and has exact < 1;
//  - canonical JSON identical on a second run.
// Usage: album_timbre_check.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::album;

namespace {

bool near(const std::optional<double>& v, double want) { return v && std::fabs(*v - want) < 1e-9; }

// A song with one pitched part per program (channel i, one note at a pitch offset), plus optional drums.
Composition song(const std::vector<int>& programs, int pitchBase, bool drums = true) {
    Composition c;
    int ch = 0;
    for (int p : programs) {
        mg::Track t;
        t.name = "part" + std::to_string(ch);
        t.role = TrackRole::Piano;
        t.channel = ch;  // at most 8 parts here, never the drum channel
        t.program = p;
        Note n;
        n.start = 480 * ch;
        n.duration = 480;
        n.pitch = pitchBase + ch;
        t.notes.push_back(n);
        c.tracks.push_back(t);
        ++ch;
    }
    if (drums) {
        mg::Track d;
        d.name = "drums";
        d.role = TrackRole::Drums;
        d.channel = kPercussionChannel;
        d.program = 81;  // never counted
        Note n;
        n.pitch = 36;
        n.duration = 120;
        d.notes.push_back(n);
        c.tracks.push_back(d);
    }
    return c;
}

Album albumOf(std::size_t n, const std::vector<int>& palette) {
    Album a;
    a.title = "Timbre check";
    a.bible.keys = {"C major"};
    for (int p : palette) a.bible.palette.push_back({"part" + std::to_string(p), p});
    for (std::size_t i = 0; i < n; ++i) {
        album::Track t;
        t.id = "t" + std::to_string(i + 1);
        t.title = "Track " + std::to_string(i + 1);
        t.key = "C major";
        a.tracks.push_back(t);
    }
    return a;
}

}  // namespace

MG_TEST_MAIN(album_timbre_check) {
    const std::vector<int> palette = {0, 32, 48};
    // ---- story 1 ----
    Composition inPal = song({0, 32, 48}, 60);
    Composition offOne = song({0, 32, 48, 81}, 62);   // 81: family 10, not a palette family
    Composition sameFamily = song({1, 32, 48}, 64);   // program 1: family 0 like palette program 0
    Composition noPitched = song({}, 60);             // drums only
    Composition emptyPart = song({0}, 60);
    emptyPart.tracks[0].notes.clear();                 // a part without notes is not counted
    {
        Album a = albumOf(6, palette);
        std::vector<const Composition*> s = {&inPal, &offOne, &sameFamily, &noPitched, &emptyPart, nullptr};
        auto r = timbreConsistency(a, s);
        CHECK(r.ok());
        const AlbumTimbre& t = r.value();
        CHECK(t.status == "measured");
        CHECK(t.tracks.size() == 6);
        CHECK(t.tracks[0].parts == 3 && near(t.tracks[0].exact, 1.0) && near(t.tracks[0].family, 1.0) && near(t.tracks[0].distance, 0.0));
        CHECK(t.tracks[1].parts == 4 && near(t.tracks[1].exact, 0.75) && near(t.tracks[1].family, 0.75) && near(t.tracks[1].distance, 0.25));
        CHECK(near(t.tracks[2].exact, 1.0 - 1.0 / 3.0) && near(t.tracks[2].family, 1.0));
        CHECK(t.tracks[3].measured && t.tracks[3].parts == 0 && !t.tracks[3].exact && !t.tracks[3].family && !t.tracks[3].distance);
        CHECK(t.tracks[4].parts == 0 && !t.tracks[4].exact);
        CHECK(!t.tracks[5].measured && t.notMeasured == std::vector<std::string>{"t6"});
        CHECK(t.measured == 3);
        CHECK(near(t.meanExact, (1.0 + 0.75 + 2.0 / 3.0) / 3.0));
        CHECK(near(t.meanFamily, (1.0 + 0.75 + 1.0) / 3.0));
        CHECK(near(t.minExact, 2.0 / 3.0) && near(t.maxExact, 1.0));
        CHECK((t.palettePrograms == std::vector<int>{0, 32, 48}) && (t.paletteFamilies == std::vector<int>{0, 4, 6}));
        CHECK((t.tracks[1].programs == std::vector<int>{0, 32, 48, 81}));
        const std::string j1 = timbreToJson(t).dump();
        auto r2 = timbreConsistency(a, s);
        CHECK(r2.ok() && timbreToJson(r2.value()).dump() == j1);
        CHECK(j1.find("\"exact\": 0.666667") != std::string::npos || j1.find("\"exact\":0.666667") != std::string::npos);
    }
    // duplicate palette programs count once
    {
        Album a = albumOf(1, {0, 0, 32, 48});
        std::vector<const Composition*> s = {&offOne};
        auto r = timbreConsistency(a, s);
        CHECK(r.ok() && (r.value().palettePrograms == std::vector<int>{0, 32, 48}) && near(r.value().tracks[0].exact, 0.75));
    }
    // statuses
    {
        Album a = albumOf(2, {});
        std::vector<const Composition*> s = {&inPal, nullptr};
        auto r = timbreConsistency(a, s);
        CHECK(r.ok() && r.value().status == "not_applicable" && !r.value().reason.empty() && !r.value().meanExact &&
              !r.value().tracks[0].exact);
        Album b = albumOf(2, palette);
        std::vector<const Composition*> none = {nullptr, nullptr};
        auto n = timbreConsistency(b, none);
        CHECK(n.ok() && n.value().status == "not_measured" && n.value().notMeasured.size() == 2 && !n.value().meanExact);
        std::vector<const Composition*> wrong = {&inPal};
        CHECK(!timbreConsistency(b, wrong).ok());
    }
    // ---- story 2: false positive rate on unrelated in-palette tracks ----
    {
        std::vector<Composition> unrelated = {song({0, 32}, 40), song({48}, 50, false), song({32, 48, 0}, 70),
                                              song({0, 48}, 55), song({32}, 66, false)};
        Composition planted = song({0, 32, 105}, 58);  // 105: banjo, off palette
        Album a = albumOf(6, palette);
        std::vector<const Composition*> s;
        for (const auto& c : unrelated) s.push_back(&c);
        s.push_back(&planted);
        auto checks = checkAlbumConstraints(a, s);
        CHECK(checks.ok());
        std::size_t flagged = 0;
        for (std::size_t i = 0; i < 5; ++i)
            if (checks.value().paletteTracks[i].outcome == "fail") ++flagged;
        std::printf("false positive rate on unrelated in-palette tracks: %zu of 5\n", flagged);
        CHECK(flagged == 0);
        CHECK(checks.value().paletteTracks[5].outcome == "fail");
        auto r = timbreConsistency(a, s);
        CHECK(r.ok());
        for (std::size_t i = 0; i < 5; ++i) CHECK(near(r.value().tracks[i].exact, 1.0));
        CHECK(r.value().tracks[5].exact && *r.value().tracks[5].exact < 1.0);
    }
    std::printf("album_timbre_check: OK\n");
    return 0;
}
