// MG-1417 core.album_links_undeclared: undeclared cross-track links in the album check
// (specs/1417-mg-1417-album-musician-guard; figures, hold-out and link count from MG-1234 by the lead decision of
// 2026-12-12). Constructed albums, one melodic part per song, notes a quarter apart unless stated:
//   1. songs 1 and 2 share a six-note figure (song 2 a fourth higher), song 3 shares nothing: one undeclared link,
//      the pair (t1, t2), the figure listed with its four steps and both songs; the same with song 2 at half tempo;
//   2. the figure declared as a bible motif, or a four-note motif inside it: held out (0 undeclared), and counted by
//      the MG-630 recurrence as one declared link; a motif that only partly overlaps the figure leaves it undeclared;
//   3. no shared figure: 0 links, no pair;
//   4. six repeated notes in two songs: one link (MG-1234 makes no exception for repeated notes);
//   5. one produced song: not_applicable, the others listed as not measured;
//   6. planted failure of AC-1: a measurement that only counts declared motifs reads 0 on album 1, so the test rejects it;
//   7. more than 8 shared figures: the count covers all of them, 8 are listed, the pairs are complete;
//   8. refusals: song versions missing for a track (ws.album.metrics), a motif that does not resolve (ws.album.bible);
//   9. the same album measured twice gives the same JSON bytes (FR-009), and the MG-695 constraint results are
//      byte-identical before and after measuring links on every album (SC-004).
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: album_undeclared_links_check.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::album;

namespace {

Composition song(const std::vector<int>& pitches, Tick spacing = 480) {
    Composition c;
    mg::Track t;
    t.name = "lead";
    t.role = TrackRole::Lead;
    t.channel = 0;
    Tick at = 0;
    for (int p : pitches) {
        Note n;
        n.start = at;
        n.duration = spacing;
        n.pitch = p;
        t.notes.push_back(n);
        at += spacing;
    }
    c.tracks.push_back(t);
    return c;
}

Album albumOf(std::size_t n) {
    Album a;
    a.title = "Links check";
    a.bible.keys = {"C major"};
    for (std::size_t i = 0; i < n; ++i) {
        album::Track t;
        t.id = "t" + std::to_string(i + 1);
        t.title = "Track " + std::to_string(i + 1);
        t.key = "C major";
        a.tracks.push_back(t);
    }
    return a;
}

std::vector<int> shifted(std::vector<int> v, int by) {
    for (int& p : v) p += by;
    return v;
}

// Planted AC-1 failure: links read from the declared motifs only.
std::size_t declaredOnlyLinks(const AlbumLinks& l) { return l.declared; }

std::string checksBytes(const Album& a, const std::vector<const Composition*>& scores) {
    auto c = checkAlbumConstraints(a, scores);
    return c.ok() ? albumChecksToJson(c.value()).dump() : "error:" + c.error().code;
}

}  // namespace

MG_TEST_MAIN(album_undeclared_links_check) {
    const std::vector<int> figure{60, 62, 64, 60, 65, 64};  // MG-1234 steps (2,0) (-4,0) (5,0) (-1,0)
    const Composition s1 = song(figure);
    const Composition s2 = song(shifted(figure, 5));
    const Composition s3 = song({60, 67, 59, 72, 61, 70});  // steps (-8,0) (12,0) (-11,0) (9,0), shared with nobody
    const std::vector<const Composition*> three{&s1, &s2, &s3};
    const std::vector<LinkStep> figureSteps{{2, 0}, {-4, 0}, {5, 0}, {-1, 0}};

    // 1. one shared undeclared figure.
    const Album a1 = albumOf(3);
    const std::string before1 = checksBytes(a1, three);
    auto l1 = albumLinks(a1, three);
    CHECK(l1.ok());
    CHECK(l1->status == "measured" && l1->reason.empty());
    CHECK(l1->figureNotes == 6);
    CHECK(l1->undeclared == 1 && l1->declared == 0);
    CHECK(l1->pairs.size() == 1 && l1->pairs[0].first == "t1" && l1->pairs[0].second == "t2");
    CHECK(l1->pairsComplete);
    CHECK(l1->figures.size() == 1);
    CHECK(l1->figures[0].steps == figureSteps);
    CHECK((l1->figures[0].tracks == std::vector<std::string>{"t1", "t2"}));
    CHECK(l1->notMeasured.empty());
    {  // song 2 at half tempo: the same figure (timing classes are ratios).
        const Composition slow = song(shifted(figure, 5), 960);
        const std::vector<const Composition*> tempo{&s1, &slow, &s3};
        auto lt = albumLinks(a1, tempo);
        CHECK(lt.ok() && lt->undeclared == 1 && lt->pairs.size() == 1);
    }

    // 6. planted failure: the declared-only measurement reads 0 links on album 1, the real one does not.
    CHECK(declaredOnlyLinks(l1.value()) == 0 && l1->undeclared >= 1);

    // 9. deterministic bytes; the MG-695 results are unchanged by measuring links.
    auto l1b = albumLinks(a1, three);
    CHECK(l1b.ok() && albumLinksToJson(l1b.value()).dump() == albumLinksToJson(l1.value()).dump());
    CHECK(checksBytes(a1, three) == before1);
    const Json j1 = albumLinksToJson(l1.value());
    CHECK(j1["undeclared"].asInt() == 1 && j1["status"].asString() == "measured");
    CHECK(j1["source"].asString() == "mg.album.links/1" && j1["pairs_complete"].asBool(false));
    CHECK(j1["pairs"].asArray().size() == 1 && j1["not_measured"].asArray().empty());
    CHECK(j1["figures"].asArray().size() == 1 && j1["figures"].asArray()[0]["steps"].asArray().size() == 4);

    // 2. declared: the whole figure, or a four-note motif inside it, is held out and counted as a declared recurrence.
    for (const char* body : {"MOTIF C4 D4 E4 C4 F4 E4; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4", "MOTIF D4 E4 C4 F4; RHYTHM 1/4 1/4 1/4 1/4"}) {
        Album a2 = albumOf(3);
        a2.bible.motifs.push_back({"FIG", body});
        const std::string before2 = checksBytes(a2, three);
        auto l2 = albumLinks(a2, three);
        CHECK(l2.ok());
        CHECK(l2->undeclared == 0 && l2->pairs.empty() && l2->figures.empty());
        CHECK(l2->declared == 1);  // found in songs 1 and 2
        CHECK(checksBytes(a2, three) == before2);
    }
    {  // partial overlap (steps 2 -4 5 7): neither contains the other, so the figure stays undeclared.
        Album a2 = albumOf(3);
        a2.bible.motifs.push_back({"NEAR", "MOTIF C4 D4 E4 C4 F4 C5; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4"});
        auto l2 = albumLinks(a2, three);
        CHECK(l2.ok() && l2->undeclared == 1 && l2->declared == 0);
    }

    // 3. no shared figure.
    {
        const Composition u2 = song({50, 53, 49, 58, 52, 51});  // steps (-4,0) (9,0) (-6,0) (-1,0)
        const std::vector<const Composition*> none{&s1, &u2, &s3};
        const Album a3 = albumOf(3);
        const std::string before3 = checksBytes(a3, none);
        auto l3 = albumLinks(a3, none);
        CHECK(l3.ok() && l3->status == "measured");
        CHECK(l3->undeclared == 0 && l3->pairs.empty() && l3->figures.empty());
        CHECK(checksBytes(a3, none) == before3);
    }

    // 4. six repeated notes are a figure like any other (MG-1234).
    {
        const Composition r1 = song({60, 60, 60, 60, 60, 60});
        const Composition r2 = song({67, 67, 67, 67, 67, 67});
        const std::vector<const Composition*> rep{&r1, &r2};
        auto l4 = albumLinks(albumOf(2), rep);
        CHECK(l4.ok() && l4->undeclared == 1 && l4->pairs.size() == 1);
        CHECK((l4->figures.size() == 1 && l4->figures[0].steps == std::vector<LinkStep>{{0, 0}, {0, 0}, {0, 0}, {0, 0}}));
    }

    // 5. one produced song.
    {
        const std::vector<const Composition*> one{&s1, nullptr, nullptr};
        const Album a5 = albumOf(3);
        auto l5 = albumLinks(a5, one);
        CHECK(l5.ok() && l5->status == "not_applicable" && !l5->reason.empty());
        CHECK((l5->notMeasured == std::vector<std::string>{"t2", "t3"}));
        CHECK(l5->undeclared == 0 && l5->declared == 0);
        CHECK(albumLinksToJson(l5.value())["status"].asString() == "not_applicable");
    }

    // 7. more than 8 shared figures (15): exact count, 8 listed, pairs complete.
    {
        std::vector<int> line;
        for (int i = 0; i < 20; ++i) line.push_back(48 + (i * i * 7) % 29);
        const Composition b1 = song(line);
        const Composition b2 = song(shifted(line, 2));
        const std::vector<const Composition*> big{&b1, &b2};
        auto l7 = albumLinks(albumOf(2), big);
        CHECK(l7.ok());
        CHECK(l7->undeclared == 15);
        CHECK(l7->figures.size() == kMaxLinkFigures);
        CHECK(l7->pairs.size() == 1 && l7->pairsComplete);
    }

    // 8. refusals.
    {
        const std::vector<const Composition*> two{&s1, &s2};
        auto bad = albumLinks(albumOf(3), two);
        CHECK(!bad.ok() && bad.error().code == "ws.album.metrics");
        Album a8 = albumOf(2);
        a8.bible.motifs.push_back({"BAD", "NOT MGL"});
        auto badMotif = albumLinks(a8, two);
        CHECK(!badMotif.ok() && badMotif.error().code == "ws.album.bible");
    }

    std::printf("album_undeclared_links_check: OK\n");
    return 0;
}
