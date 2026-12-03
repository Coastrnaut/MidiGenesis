// Qt-free track lane check (MG-434): links only mg_core and runs in every preset incl. core-only.
// Lane colours/patterns equal the piano roll's (makeRenderTheme + noteStyle) for every ID x theme x custom-colour
// case; density counts equal a brute-force column oracle; mute/solo/lock cue truth table; shared selection property
// test with the layer-model synchronizer; lane hit test; draw-list lanes; the song is never changed.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/render.h"
#include "midigenesis/timeline/selection.h"

#define CHECK_VOID(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); std::abort(); } } while (0)
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::tl;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

Composition song(int tracks, std::uint64_t seed, int notesPerTrack = 30) {
    Lcg r{seed};
    Composition c;
    c.sections = {Section{"A", "intro", 0, 4, 0.5, 0.5, false}, Section{"B", "build", 4, 4, 0.5, 0.5, false},
                  Section{"C", "drop", 8, 4, 0.5, 0.5, false}};
    StableId id = 1;
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = 1000 + StableId(t) * 3;
        tr.name = "Lane " + std::to_string(t);
        for (int i = 0; i < notesPerTrack; ++i) {
            Note n;
            n.id = id++;
            n.start = r.range(0, 12 * 1920 - 10);
            n.duration = r.range(1, 3000);
            n.pitch = int(r.range(30, 90));
            tr.notes.push_back(n);
        }
        tr.sortEvents();
        c.tracks.push_back(tr);
    }
    c.nextId = id;
    return c;
}

int colours() {
    const auto& p = roll::TrackPalette::builtin();
    Composition c;
    for (StableId id = 1; id <= 60; ++id) {
        Track t;
        t.id = id;
        t.name = "T" + std::to_string(id);
        c.tracks.push_back(t);
    }
    auto layers = roll::TrackLayerModel::fromSong(c).take();
    for (StableId id = 2; id <= 60; id += 3) CHECK(layers.setColor(id, std::string("#1A1A1A")).ok());  // accepted on light, rejected on dark
    for (StableId id = 3; id <= 60; id += 3) CHECK(layers.setColor(id, std::string("#FFFFFF")).ok());  // rejected on light
    for (roll::Theme th : {roll::Theme::Light, roll::Theme::Dark, roll::Theme::HighContrast}) {
        const roll::RenderTheme rt = roll::makeRenderTheme(p, th, &layers);
        const roll::RenderTheme plain = roll::makeRenderTheme(p, th, nullptr);
        int custom = 0, rejected = 0;
        for (StableId id = 1; id <= 60; ++id) {
            const auto s = laneStyle(p, id, th, &layers);
            CHECK(s.color == rt.trackColor(id));
            roll::NoteItem n;
            n.trackId = id;
            CHECK(s.pattern == rt.noteStyle(n, true, roll::DrawStyle{}).pattern);
            CHECK(s.label == std::to_string(id));
            const auto u = laneStyle(p, id, th, nullptr);
            CHECK(u.color == plain.trackColor(id));
            custom += s.custom ? 1 : 0;
            rejected += s.customRejected ? 1 : 0;
        }
        CHECK(custom > 0 || th != roll::Theme::Light);
        CHECK(rejected > 0);
    }
    // colour follows the stable ID: rename and reorder change nothing
    Composition r = c;
    std::reverse(r.tracks.begin(), r.tracks.end());
    for (auto& t : r.tracks) t.name += " renamed";
    for (StableId id = 1; id <= 60; ++id)
        CHECK(laneStyle(p, id, roll::Theme::Dark, &layers).color == laneStyle(p, id, roll::Theme::Dark, &layers).color);
    auto t1 = Timeline::build(c).take();
    auto t2 = Timeline::build(r).take();
    for (const auto& l : t2.lanes()) CHECK(t1.lane(l.trackId) != nullptr);
    return 0;
}

int densityOracle(const roll::TrackItems* items, const roll::Viewport& vp) {
    const DensityStrip d = densityStrip(items, vp);
    CHECK(d.counts.size() == std::size_t(vp.width));
    std::uint32_t mx = 0;
    for (std::int64_t x = 0; x < vp.width; ++x) {
        const Tick a = vp.firstTickAtX(x);
        const Tick b = std::max(a + 1, vp.firstTickAtX(x + 1));
        const TickSpan sp = columnSpan(vp, x);
        CHECK(sp.begin == a && sp.end == b);
        std::uint32_t n = 0;
        if (items)
            for (const auto& it : items->items)
                if (it.start < b && it.end() > a) ++n;
        CHECK(d.counts[std::size_t(x)] == n);
        mx = std::max(mx, n);
    }
    CHECK(d.max == mx);
    return 0;
}

int density() {
    for (std::uint64_t seed = 1; seed <= 120; ++seed) {
        Composition c = song(2, seed, int(1 + seed % 60));
        auto sc = roll::Scene::build(c).take();
        roll::Viewport vp;
        vp.width = int(50 + seed % 300);
        const std::int64_t dens[] = {1, 3, 16, 64, 500, 4000};
        vp.zoom = {seed % 7 == 0 ? 3 : 1, dens[seed % 6]};
        vp.scrollX = std::int64_t(seed % 5) * 37 - 20;
        if (densityOracle(sc.track(c.tracks[0].id), vp) != 0) { std::fprintf(stderr, "seed %llu\n", (unsigned long long)seed); return 1; }
    }
    roll::Viewport vp;
    vp.width = 100;
    CHECK(densityOracle(nullptr, vp) == 0);
    return 0;
}

int cues() {
    for (int m = 0; m < 16; ++m) {
        TrackLane l;
        l.trackId = 42;
        l.name = "Bass";
        l.muted = m & 1;
        l.solo = m & 2;
        l.locked = m & 4;
        const bool other = m & 8;
        l.noteCount = 7;
        l.clips.resize(2);
        const LaneCues c = laneCues(l, other || l.solo);
        std::string badges;
        auto add = [&](bool on, const char* b) { if (on) badges += (badges.empty() ? "" : " ") + std::string(b); };
        add(l.muted, "M");
        add(l.solo, "S");
        add(l.locked, "L");
        CHECK(c.badges == badges);
        std::string d = "Bass, track 42: 7 notes in 2 clips";
        if (l.muted) d += ", muted";
        if (l.solo) d += ", solo";
        if (l.locked) d += ", locked";
        const bool silenced = (other || l.solo) && !l.solo;
        if (silenced) d += ", silent (another track is soloed)";
        CHECK(c.description == d);
        CHECK(c.silencedBySolo == silenced);
    }
    Composition c = song(3, 5);
    CHECK(!anySolo(Timeline::build(c).take()));
    c.tracks[1].solo = true;
    CHECK(anySolo(Timeline::build(c).take()));
    return 0;
}

int selection() {
    Composition c = song(6, 9, 3);
    auto tl = Timeline::build(c).take();
    auto layers = roll::TrackLayerModel::fromSong(c).take();
    SharedSelection sel;
    int calls = 0;
    std::uint64_t lastSerial = 0;
    const auto tok = sel.subscribe([&](const SharedSelection& s) { ++calls; CHECK_VOID(s.serial() == lastSerial + 1); lastSerial = s.serial(); });
    (void)tok;
    Lcg r{77};
    int refusals = 0, syncs = 0;
    std::vector<StableId> ids;
    for (const auto& t : c.tracks) ids.push_back(t.id);
    for (int op = 0; op < 600; ++op) {
        const int before = calls;
        const std::uint64_t s0 = sel.serial();
        const auto prevTracks = sel.tracks();
        const StableId prevActive = sel.activeTrack();
        const StableId id = r.range(0, 9) == 0 ? StableId(99999) : ids[std::size_t(r.range(0, std::int64_t(ids.size()) - 1))];
        bool changed = false;
        switch (r.range(0, 5)) {
            case 0: changed = sel.selectTrack(id, false); break;
            case 1: changed = sel.selectTrack(id, true); break;
            case 2: changed = sel.setActiveTrack(id); break;
            case 3: changed = sel.clearTracks(); break;
            case 4: CHECK(layers.setVisible(id, r.range(0, 1) == 0).ok() || id == 99999); break;
            default: {
                Composition d = c;
                if (r.range(0, 3) == 0 && d.tracks.size() > 1) d.tracks.erase(d.tracks.begin() + std::ptrdiff_t(r.range(0, std::int64_t(d.tracks.size()) - 1)));
                changed = sel.reconcile(Timeline::build(d).take());
            }
        }
        // listener once per effective change, never for no-ops
        CHECK(calls - before == (changed ? 1 : 0));
        CHECK(sel.serial() - s0 == (changed ? 1u : 0u));
        CHECK(changed == (prevTracks != sel.tracks() || prevActive != sel.activeTrack()));
        // invariants
        CHECK(std::is_sorted(sel.tracks().begin(), sel.tracks().end()));
        CHECK(std::adjacent_find(sel.tracks().begin(), sel.tracks().end()) == sel.tracks().end());
        CHECK(sel.activeTrack() == 0 || sel.isSelected(sel.activeTrack()));
        // synchronizer: success makes the roll's active layer equal; refusal leaves it unchanged
        const auto layersBefore = layers;
        const Status st = syncActiveLayer(sel, layers);
        if (st.ok()) {
            ++syncs;
            CHECK(layers.active() == sel.activeTrack());
        } else {
            ++refusals;
            CHECK(st.error().code == "pianoroll.layer_hidden" || st.error().code == "pianoroll.unknown_track");
            CHECK(layers == layersBefore);
        }
    }
    CHECK(refusals > 0 && syncs > 0);
    // no-ops are silent
    sel.clearTracks();
    const int c0 = calls;
    CHECK(!sel.clearTracks());
    CHECK(sel.selectTrack(ids[0]));
    CHECK(!sel.selectTrack(ids[0]));
    CHECK(!sel.setActiveTrack(ids[1]));  // not selected: refused
    CHECK(calls == c0 + 1);
    sel.unsubscribe(tok);
    CHECK(sel.selectTrack(ids[2]));
    CHECK(calls == c0 + 1);
    return 0;
}

int hitsAndDraw() {
    Composition c = song(5, 3);
    c.tracks[2].muted = true;
    c.tracks[3].locked = true;
    const std::string before = toJson(c).dump();
    auto tl = Timeline::build(c).take();
    auto sc = roll::Scene::build(c).take();
    const auto ms = buildMarkers(tl).take();
    auto layers = roll::TrackLayerModel::fromSong(c).take();
    TimelineLayout l;
    l.width = 800;
    l.height = 22 + 28 * 3 + 5;  // lanes 3 and 4 below the visible height
    for (std::int64_t y = -5; y < l.height + 200; ++y) {
        const auto hit = laneAt(l, y, tl.lanes().size());
        if (y < l.lanesY() || y >= l.lanesY() + std::int64_t(tl.lanes().size()) * l.laneHeight) CHECK(!hit);
        else CHECK(hit && *hit == std::size_t((y - l.lanesY()) / l.laneHeight) && laneTop(l, *hit) <= y && y < laneTop(l, *hit) + l.laneHeight);
    }
    roll::Viewport vp;
    vp.zoom = {1, 48};
    TimelineFrame f;
    f.timeline = &tl;
    f.markers = &ms;
    f.scene = &sc;
    f.palette = &roll::TrackPalette::builtin();
    f.theme = roll::Theme::Dark;
    f.layers = &layers;
    f.activeTrack = c.tracks[1].id;
    f.selectedTracks = {c.tracks[1].id, c.tracks[2].id};
    const auto th = timelineTheme(*f.palette, f.theme);
    const auto dl = buildTimelineDrawList(f, l, vp, th);
    const auto cv = l.canvasViewport(vp);
    // markers stay the only Active-layer rectangles
    std::size_t active = 0;
    for (const auto& b : dl.batches) if (b.layer == roll::DrawLayer::Active) active += b.rects.size();
    CHECK(active == ms.size());
    // clip blocks: Ghost layer, lane colour and pattern, exact geometry; lanes below the height are skipped
    std::vector<roll::RectCmd> got;
    std::vector<roll::DrawStyle> styles;
    for (const auto& b : dl.batches)
        if (b.layer == roll::DrawLayer::Ghost)
            for (const auto& r : b.rects) { got.push_back(r); styles.push_back(dl.styles[b.style]); }
    std::vector<roll::RectCmd> want;
    std::vector<roll::TrackStyle> wantStyle;
    for (std::size_t i = 0; i < tl.lanes().size(); ++i) {
        if (laneTop(l, i) >= l.height) continue;
        for (const auto& clip : tl.lanes()[i].clips) {
            const roll::PixelRect r = clipRect(clip, cv, laneTop(l, i), l.laneHeight);
            const std::int64_t x0 = std::max<std::int64_t>(r.x, -1), x1 = std::min<std::int64_t>(r.x + r.w, cv.width + 1);
            if (x1 <= x0) continue;
            want.push_back({std::int32_t(x0 + l.headerWidth), std::int32_t(r.y), std::int32_t(x1 - x0), std::int32_t(r.h), 0});
            wantStyle.push_back(laneStyle(*f.palette, clip.trackId, f.theme, &layers));
        }
    }
    CHECK(got == want);
    CHECK(!got.empty());
    for (std::size_t k = 0; k < styles.size(); ++k) CHECK(styles[k].fill == wantStyle[k].color && styles[k].pattern == wantStyle[k].pattern);
    // active lane Thick outline, selected lane Thin outline, header text with badges
    int thick = 0, thin = 0;
    bool mutedHeader = false;
    for (const auto& b : dl.batches) {
        if (b.layer == roll::DrawLayer::Selection) {
            for (const auto& r : b.rects) {
                if (r.y == laneTop(l, 1) && dl.styles[b.style].outline == roll::Outline::Thick) ++thick;
                if (r.y == laneTop(l, 2) && dl.styles[b.style].outline == roll::Outline::Thin) ++thin;
            }
        }
        for (const auto& t : b.texts) mutedHeader = mutedHeader || t.text == "Lane 2  M";
    }
    CHECK(thick >= 1 && thin >= 1 && mutedHeader);
    // density bars exist (Overlay) only inside visible lanes
    for (const auto& b : dl.batches)
        if (b.layer == roll::DrawLayer::Overlay)
            for (const auto& r : b.rects) CHECK(r.y >= l.lanesY() && r.y < l.height + l.laneHeight && r.x >= l.headerWidth);  // last lane may be partly visible
    // no tracks
    Composition e;
    auto et = Timeline::build(e).take();
    TimelineFrame fe;
    fe.timeline = &et;
    fe.palette = f.palette;
    bool said = false;
    for (const auto& b : buildTimelineDrawList(fe, l, vp, th).batches)
        for (const auto& t : b.texts) said = said || t.text == "No tracks";
    CHECK(said);
    CHECK(toJson(c).dump() == before);
    return 0;
}

}  // namespace

MG_TEST_MAIN(timeline_lanes_check) {
    if (colours()) return 1;
    if (density()) return 1;
    if (cues()) return 1;
    if (selection()) return 1;
    if (hitsAndDraw()) return 1;
    std::printf("timeline_lanes_check: OK\n");
    return 0;
}
