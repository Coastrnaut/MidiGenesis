// Qt-free layered piano roll multi-track check (MG-411): links only mg_core and runs in every preset incl. core-only.
// Committed drawn-note fixture (layer, track, note, rectangle, paint order), all visible tracks drawn once with the
// active track in front and context tracks in layer order (also when two tracks share a style), hidden layers absent,
// front-most drawn note equal to hit testing at every pixel, bounded batching, determinism and the empty song.
// Usage: pianoroll_multitrack_check <fixture.txt>            compare with the committed fixture
//        pianoroll_multitrack_check --write-fixture <path>   regenerate it (review the diff by hand)
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

std::vector<StableId> bruteVisible(const Scene& s, const LayerOrder& o, const Viewport& vp) {
    std::vector<StableId> ids;
    for (const auto& lv : o.layers) {
        const TrackItems* t = s.track(lv.trackId);
        if (!t || !lv.visible) continue;
        for (const auto& n : t->items) {
            const PixelRect r = vp.noteRect(n);
            if (r.x < vp.width && r.x + r.w > 0 && r.y < vp.height && r.y + r.h > 0) ids.push_back(n.noteId);
        }
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

// Layering invariants for any scene/order: each visible note once, nothing hidden, context tracks in layer order,
// active after all context notes, notes of one batch from one track, batch count bounded per track run.
int checkLayering(const Scene& s, const LayerOrder& o, const Viewport& vp, const RenderTheme& th) {
    const DrawList dl = buildDrawList(s, o, vp, th);
    const std::vector<DrawnNote> dn = drawnNotes(dl, s);
    std::vector<StableId> ids;
    for (const auto& d : dn) ids.push_back(d.noteId);
    std::sort(ids.begin(), ids.end());
    CHECK(std::adjacent_find(ids.begin(), ids.end()) == ids.end());  // once
    CHECK(ids == bruteVisible(s, o, vp));                              // every visible in-view note, nothing hidden
    std::map<StableId, std::size_t> rank;
    for (std::size_t i = 0; i < o.layers.size(); ++i) rank[o.layers[i].trackId] = i;
    std::size_t lastRank = 0;
    bool seenActive = false;
    for (std::size_t i = 0; i < dn.size(); ++i) {
        const DrawnNote& d = dn[i];
        CHECK(d.paintIndex == i);
        CHECK(s.findNote(d.noteId) && s.findNote(d.noteId)->trackId == d.trackId);
        CHECK((d.layer == DrawLayer::Active) == (d.trackId == o.active));
        if (d.layer == DrawLayer::Active) {
            seenActive = true;
        } else {
            CHECK(!seenActive);           // every context note before every active note
            CHECK(rank[d.trackId] >= lastRank);  // context tracks back to front in layer order
            lastRank = rank[d.trackId];
        }
    }
    // Bounded batching: each note batch holds one track; per track at most one batch per style.
    std::set<std::pair<StableId, std::uint32_t>> runs;
    std::size_t noteBatches = 0;
    for (const auto& b : dl.batches) {
        if (b.layer != DrawLayer::Ghost && b.layer != DrawLayer::Active) continue;
        std::set<StableId> tracks;
        for (const auto& r : b.rects) tracks.insert(s.findNote(r.noteId)->trackId);
        CHECK(tracks.size() == 1);
        CHECK(runs.insert({*tracks.begin(), b.style}).second);
        ++noteBatches;
    }
    CHECK(noteBatches <= dl.styles.size() * o.layers.size());
    return 0;
}

int checkFixture(const char* path, bool write) {
    const MultiTrack f = multiTrack();
    auto s = Scene::build(f.song);
    CHECK(s.ok());
    const LayerOrder o = multiTrackOrder(f);
    const Viewport vp = multiTrackView();
    const RenderTheme th = multiTrackTheme(f);
    const DrawList dl = buildDrawList(s.value(), o, vp, th);
    const std::string text = drawnNotesText(dl, s.value(), o.active);
    if (write) {
        std::ofstream out(path, std::ios::binary);
        out << text;
        std::printf("wrote %s (%zu bytes)\n", path, text.size());
        return out ? 0 : 1;
    }
    std::ifstream in(path, std::ios::binary);
    CHECK(in.good());
    std::stringstream ss;
    ss << in.rdbuf();
    std::string want = ss.str();
    want.erase(std::remove(want.begin(), want.end(), '\r'), want.end());  // tolerate a CRLF checkout
    if (text != want) {
        std::fprintf(stderr, "fixture mismatch; produced:\n%s", text.c_str());
        return 1;
    }
    CHECK(text == drawnNotesText(buildDrawList(s.value(), o, vp, th), s.value(), o.active));  // deterministic
    CHECK(checkLayering(s.value(), o, vp, th) == 0);

    // Expected layers and identity by construction: hidden D never drawn, B is the only Active track, and every note
    // of A, B and C is in view (C's note at tick 2400 starts at x = 300, partly beyond the right edge).
    const std::vector<DrawnNote> dn = drawnNotes(dl, s.value());
    for (const auto& d : dn) CHECK(d.trackId != f.d);
    for (const auto& d : dn) CHECK((d.trackId == f.b) == (d.layer == DrawLayer::Active));
    CHECK(dn.size() == f.song.tracks[0].notes.size() + f.song.tracks[1].notes.size() + f.song.tracks[2].notes.size());

    // Front-most drawn note equals hit testing over all visible layers (active first) at every pixel.
    int overlapPixels = 0;
    for (std::int64_t y = 0; y < vp.height; ++y)
        for (std::int64_t x = 0; x < vp.width; ++x) {
            const auto top = topDrawnNoteAt(dn, x, y);
            const HitResult h = hitTest(s.value(), o, vp, x, y, HitPolicy::AllEditable);
            CHECK(top.has_value() == h.hit());
            if (top) CHECK(top->noteId == h.top.noteId && top->trackId == h.top.trackId);
            int covering = 0;
            for (const auto& d : dn) covering += d.contains(x, y);
            overlapPixels += covering >= 2;
            if (h.hit()) CHECK(std::size_t(covering) == h.candidates.size());
        }
    CHECK(overlapPixels > 500);  // the fixture really overlaps across tracks
    CHECK(!topDrawnNoteAt(dn, -1, 0).has_value());
    std::printf("fixture: OK (%zu drawn notes, %d overlap pixels)\n", dn.size(), overlapPixels);
    return 0;
}

int checkSameStyleStacking() {
    // SC-004: A and C share a colour; B lies between them in layer order; D is active. Old global batch merging
    // painted C together with A (behind B). Stacking must follow layer order.
    MultiTrack f = multiTrack();
    auto s = Scene::build(f.song);
    CHECK(s.ok());
    LayerOrder o;
    o.layers = {{f.a, true, true}, {f.b, true, true}, {f.c, true, true}, {f.d, true, true}};
    o.active = f.d;
    RenderTheme th = multiTrackTheme(f);
    th.trackColor = [f](StableId id) { return id == f.b ? Rgba{30, 110, 220, 255} : id == f.d ? Rgba{0, 0, 0, 255} : Rgba{200, 40, 40, 255}; };
    const Viewport vp = multiTrackView();
    const DrawList dl = buildDrawList(s.value(), o, vp, th);
    const std::vector<DrawnNote> dn = drawnNotes(dl, s.value());
    std::uint32_t lastA = 0, firstB = UINT32_MAX, lastB = 0, firstC = UINT32_MAX;
    for (const auto& d : dn) {
        if (d.trackId == f.a) lastA = std::max(lastA, d.paintIndex);
        if (d.trackId == f.b) { firstB = std::min(firstB, d.paintIndex); lastB = std::max(lastB, d.paintIndex); }
        if (d.trackId == f.c) firstC = std::min(firstC, d.paintIndex);
    }
    CHECK(lastA < firstB && lastB < firstC);
    CHECK(checkLayering(s.value(), o, vp, th) == 0);
    // At a pixel covered by B (note 240..720 at pitch 60) and C (360..600 at 60), C is front-most among context.
    const std::int64_t x = 400 / 8 + 5, y = vp.yOfPitch(60) + 3;
    const auto top = topDrawnNoteAt(dn, x, y);
    CHECK(top && top->trackId == f.d);  // D (active) has 0..1920 at pitch 60: in front of everything
    o.layers[3].visible = false;
    o.active = 0;
    const std::vector<DrawnNote> dn2 = drawnNotes(buildDrawList(s.value(), o, vp, th), s.value());
    const auto top2 = topDrawnNoteAt(dn2, x, y);
    CHECK(top2 && top2->trackId == f.c);
    std::puts("same-style stacking: OK");
    return 0;
}

int checkEdgeCases() {
    const MultiTrack f = multiTrack();
    auto s = Scene::build(f.song);
    CHECK(s.ok());
    const Viewport vp = multiTrackView();
    const RenderTheme th = multiTrackTheme(f);
    // Hidden active layer: nothing Active, context still drawn.
    LayerOrder o = multiTrackOrder(f);
    o.layers[1].visible = false;
    for (const auto& d : drawnNotes(buildDrawList(s.value(), o, vp, th), s.value())) CHECK(d.layer == DrawLayer::Ghost && d.trackId != f.b);
    CHECK(checkLayering(s.value(), o, vp, th) == 0);
    // Unknown layer IDs ignored; tracks absent from the order not drawn.
    LayerOrder partial;
    partial.layers = {{9999, true, true}, {f.c, true, true}};
    partial.active = f.c;
    for (const auto& d : drawnNotes(buildDrawList(s.value(), partial, vp, th), s.value())) CHECK(d.trackId == f.c);
    // No visible layers: no identities.
    LayerOrder none = multiTrackOrder(f);
    for (auto& l : none.layers) l.visible = false;
    CHECK(drawnNotes(buildDrawList(s.value(), none, vp, th), s.value()).empty());
    // Empty song.
    auto es = Scene::build(Composition{});
    CHECK(es.ok());
    const DrawList ed = buildDrawList(es.value(), LayerOrder::fromScene(es.value()), vp, th);
    CHECK(drawnNotes(ed, es.value()).empty());
    CHECK(drawnNotesText(ed, es.value(), 0) == "mg.drawnNotes v1 320x120 active=0\n");
    std::puts("edge cases: OK");
    return 0;
}

int checkRandom() {
    // 8 tracks, 2,000 notes, random visibility/active/order and duplicate colours: layering invariants and
    // front-most == hit test on a pixel grid.
    Lcg g{411};
    for (int round = 0; round < 6; ++round) {
        Composition c;
        for (int t = 0; t < 8; ++t) fxTrack(c, "T" + std::to_string(t));
        for (int i = 0; i < 2000; ++i)
            c.tracks[std::size_t(g.range(0, 7))].notes.push_back(fxNote(c, g.range(0, 8 * 1920), g.range(30, 1200), int(g.range(50, 76))));
        auto s = Scene::build(c);
        CHECK(s.ok());
        LayerOrder o = LayerOrder::fromScene(s.value());
        for (std::size_t i = o.layers.size(); i > 1; --i) std::swap(o.layers[i - 1], o.layers[std::size_t(g.range(0, std::int64_t(i) - 1))]);
        for (auto& l : o.layers) l.visible = g.range(0, 4) != 0;
        o.active = o.layers[std::size_t(g.range(0, 7))].trackId;
        RenderTheme th;
        th.trackColor = [](StableId id) { return Rgba{std::uint8_t(60 * (id % 3)), 90, 140, 255}; };  // only 3 colours
        Viewport vp;
        vp.width = 400;
        vp.height = 200;
        vp.zoom = {1, std::int64_t(4 + round)};
        vp.scrollX = g.range(0, 400);
        vp.scrollY = (127 - 78) * vp.rowHeight;
        CHECK(checkLayering(s.value(), o, vp, th) == 0);
        const std::vector<DrawnNote> dn = drawnNotes(buildDrawList(s.value(), o, vp, th), s.value());
        for (std::int64_t y = 0; y < vp.height; y += 3)
            for (std::int64_t x = 0; x < vp.width; x += 3) {
                const auto top = topDrawnNoteAt(dn, x, y);
                const HitResult h = hitTest(s.value(), o, vp, x, y, HitPolicy::AllEditable);
                CHECK(top.has_value() == h.hit());
                if (top) CHECK(top->noteId == h.top.noteId);
            }
    }
    std::puts("random: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_multitrack_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--write-fixture") return checkFixture(argv[2], true);
    if (argc != 2) {
        std::fprintf(stderr, "usage: pianoroll_multitrack_check <fixture.txt> | --write-fixture <path>\n");
        return 2;
    }
    if (checkFixture(argv[1], false) || checkSameStyleStacking() || checkEdgeCases() || checkRandom()) return 1;
    std::puts("pianoroll_multitrack_check: OK");
    return 0;
}
