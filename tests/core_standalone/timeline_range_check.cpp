// Qt-free range scope check (MG-435): links only mg_core and runs in every preset incl. core-only.
// Scopes from bars, sections and ticks equal a brute-force oracle (ticks, bars, note IDs, held-over and locked
// counts, section keys) on a variable-meter fixture and randomized songs with random track subsets; refusals;
// stale detection and remap; deterministic scope document; shared-selection range notifications; the visible scope
// band in the draw list; the song is never changed.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/render.h"
#include "midigenesis/timeline/selection.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::tl;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

bool validNote(const Note& n) { return n.duration > 0 && n.pitch >= 0 && n.pitch <= 127 && n.start >= 0 && n.end() <= roll::kMaxTick; }

// Brute-force expected scope.
RangeScope oracle(const Composition& c, Tick b, Tick e, std::vector<StableId> tracks, const std::string& fp) {
    RangeScope s;
    s.begin = b;
    s.end = e;
    s.firstBar = c.timeMap.tickToBar(b).bar;
    s.endBar = c.timeMap.tickToBar(e - 1).bar + 1;
    s.barAligned = c.timeMap.tickToBar(b).tickInBar == 0 && c.timeMap.tickToBar(e).tickInBar == 0;
    if (tracks.empty())
        for (const auto& t : c.tracks) tracks.push_back(t.id);
    std::sort(tracks.begin(), tracks.end());
    tracks.erase(std::unique(tracks.begin(), tracks.end()), tracks.end());
    s.tracks = tracks;
    for (const auto& t : c.tracks) {
        if (!std::binary_search(tracks.begin(), tracks.end(), t.id)) continue;
        for (const auto& n : t.notes) {
            if (!validNote(n)) continue;
            if (n.start >= b && n.start < e) {
                s.notes.push_back(n.id);
                if (n.locked || t.locked) ++s.locked;
            } else if (n.start < b && n.end() > b) {
                ++s.heldOver;
            }
        }
    }
    std::sort(s.notes.begin(), s.notes.end());
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const Tick sb = c.timeMap.barToTick(c.sections[i].startBar), se = c.timeMap.barToTick(c.sections[i].startBar + c.sections[i].bars);
        if (sb < e && b < se) s.sections.push_back(sectionKey(i, c.sections[i]));
    }
    s.fingerprint = fp;
    return s;
}

Composition fixture() {
    Composition c;
    c.timeMap = TimeMap(480);
    c.timeMap.setMeter(4, 3, 4);
    c.timeMap.setMeter(10, 6, 8);
    c.sections = {Section{"Intro", "intro", 0, 4, 0.3, 0.3, false}, Section{"Rise", "build", 4, 4, 0.5, 0.5, true},
                  Section{"Main", "theme", 8, 6, 0.8, 0.6, false}};
    StableId id = 1;
    for (int t = 0; t < 4; ++t) {
        Track tr;
        tr.id = 10 + StableId(t);
        tr.name = "Secret name " + std::to_string(t);
        tr.locked = t == 3;
        for (int i = 0; i < 40; ++i) {
            Note n;
            n.id = id++;
            n.start = Tick(i) * 700 + t * 31;
            n.duration = (i % 5 == 0) ? 3000 : 200;
            n.pitch = 40 + t * 7;
            n.locked = i % 9 == 0;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    c.nextId = id;
    return c;
}

int fixed() {
    Composition c = fixture();
    const std::string before = toJson(c).dump();
    auto tl = Timeline::build(c).take();
    // bars 5..8 (1-based) = 0-based [4, 8) in 3/4 after bar 4
    auto s = selectBars(tl, c, 4, 8, {11});
    CHECK(s.ok());
    CHECK(s.value() == oracle(c, c.timeMap.barToTick(4), c.timeMap.barToTick(8), {11}, tl.fingerprint()));
    CHECK(s->begin == 7680 && s->end == 7680 + 4 * 1440 && s->barAligned && s->firstBar == 4 && s->endBar == 8);
    CHECK(s->sections == std::vector<std::string>{sectionKey(1, c.sections[1])});
    CHECK(s->heldOver > 0);
    // section scope: all tracks, exact region
    auto sec = selectSectionRange(tl, c, 2);
    CHECK(sec.ok());
    CHECK(sec->begin == tl.sections()[2].begin && sec->end == tl.sections()[2].end && sec->tracks.size() == 4);
    CHECK(sec.value() == oracle(c, tl.sections()[2].begin, tl.sections()[2].end, {}, tl.fingerprint()));
    CHECK(sec->locked >= 40 / 9);  // track 13 is locked: all its notes count
    // tick scope, not bar aligned
    auto tk = selectTicks(tl, c, 1000, 5000, {10, 13});
    CHECK(tk.ok() && !tk->barAligned);
    CHECK(tk.value() == oracle(c, 1000, 5000, {10, 13}, tl.fingerprint()));
    // extend and columns
    CHECK(extendBars(9, 4).first == 4 && extendBars(9, 4).end == 10);
    CHECK(extendBars(4, 9).first == 4 && extendBars(4, 9).end == 10);
    CHECK(extendBars(6, 6).first == 6 && extendBars(6, 6).end == 7);
    roll::Viewport vp;
    vp.zoom = {1, 40};
    for (std::int64_t x = 0; x < 600; x += 7) CHECK(barAtColumn(tl, vp, x) == c.timeMap.tickToBar(vp.firstTickAtX(x)).bar);
    CHECK(barAtColumn(tl, vp, -50) == 0);
    // refusals
    CHECK(selectBars(tl, c, 5, 5).error().code == "timeline.range_empty");
    CHECK(selectTicks(tl, c, 10, 10).error().code == "timeline.range_empty");
    CHECK(selectTicks(tl, c, -1, 10).error().code == "timeline.range_bounds");
    CHECK(selectTicks(tl, c, 0, roll::kMaxTick + 1).error().code == "timeline.range_bounds");
    CHECK(selectBars(tl, c, -1, 3).error().code == "timeline.range_bounds");
    CHECK(selectBars(tl, c, 0, 2'000'000'000).error().code == "timeline.range_bounds");
    CHECK(selectBars(tl, c, 0, 2, {999}).error().code == "timeline.unknown_track");
    CHECK(selectSectionRange(tl, c, 7).error().code == "timeline.unknown_section");
    Composition other = c;
    other.tracks[0].notes[0].pitch += 1;
    CHECK(selectBars(tl, other, 0, 2).error().code == "timeline.timeline_stale");
    // validate and remap
    CHECK(validateScope(s.value(), c).ok());
    CHECK(validateScope(s.value(), other).error().code == "timeline.selection_stale");
    auto tlo = Timeline::build(other).take();
    auto rm = remapScope(s.value(), tlo, other);
    CHECK(rm.ok() && rm.value() == selectBars(tlo, other, 4, 8, {11}).value());
    Composition moved = c;  // section edit: stale, and remap re-derives the section keys
    moved.sections[1].startBar = 5;
    CHECK(validateScope(s.value(), moved).error().code == "timeline.selection_stale");
    auto tlm = Timeline::build(moved).take();
    auto rmm = remapScope(s.value(), tlm, moved);
    CHECK(rmm.ok() && rmm.value() == oracle(moved, s->begin, s->end, {11}, tlm.fingerprint()));
    CHECK(rmm->sections != s->sections);
    Composition removed = c;
    removed.tracks.erase(removed.tracks.begin() + 1);  // track 11 gone
    auto tlr = Timeline::build(removed).take();
    CHECK(remapScope(s.value(), tlr, removed).error().code == "timeline.unknown_track");
    auto multi = selectBars(tl, c, 0, 4, {10, 11, 12}).take();
    auto rm2 = remapScope(multi, tlr, removed);
    CHECK(rm2.ok() && (rm2->tracks == std::vector<StableId>{10, 12}));
    // document: deterministic, complete, IDs and counts only
    const std::string doc = scopeJson(s.value()).dump();
    CHECK(doc == scopeJson(s.value()).dump());
    for (const char* k : {"\"kind\":\"mg.timelineScope\"", "\"version\":1", "\"fingerprint\"", "\"ticks\"", "\"bars\"", "\"barAligned\"",
                          "\"tracks\"", "\"notes\"", "\"sections\"", "\"heldOver\"", "\"locked\"", "\"first\":5", "\"last\":8"})
        CHECK(doc.find(k) != std::string::npos);
    CHECK(doc.find("Secret") == std::string::npos);
    // text
    const std::string txt = scopeText(s.value(), tl);
    CHECK(txt.rfind("Bars 5-8 (build 'Rise'), 1 track, " + std::to_string(s->notes.size()) + " notes", 0) == 0);
    CHECK(txt.find("held over") != std::string::npos);
    CHECK(scopeText(tk.value(), tl).rfind("Ticks 1000-5000 (bars 1-3)", 0) == 0);
    CHECK(toJson(c).dump() == before);
    return 0;
}

int randomized() {
    for (std::uint64_t seed = 1; seed <= 220; ++seed) {
        Lcg r{seed * 1315423911ULL + 5};
        Composition c;
        c.timeMap = TimeMap(int(r.range(1, 4)) * 24);
        for (int i = int(r.range(0, 3)); i > 0; --i) {
            const int dens[] = {2, 4, 8};
            c.timeMap.setMeter(int(r.range(1, 16)), int(r.range(1, 9)), dens[r.range(0, 2)]);
        }
        for (int i = int(r.range(0, 4)); i > 0; --i)
            c.sections.push_back(Section{"s" + std::to_string(i), "x", int(r.range(0, 20)), int(r.range(1, 6)), 0.5, 0.5, false});
        StableId id = 1;
        for (int t = int(r.range(1, 4)); t > 0; --t) {
            Track tr;
            tr.id = 100 + StableId(t);
            tr.locked = r.range(0, 4) == 0;
            for (int i = int(r.range(0, 50)); i > 0; --i) {
                Note n;
                n.id = id++;
                n.start = r.range(-3, 3000);
                n.duration = r.range(-1, 400);
                n.pitch = int(r.range(0, 128));
                n.locked = r.range(0, 5) == 0;
                tr.notes.push_back(n);
            }
            c.tracks.push_back(tr);
        }
        c.nextId = id;
        auto tl = Timeline::build(c).take();
        std::vector<StableId> sub;
        for (const auto& t : c.tracks)
            if (r.range(0, 1)) sub.push_back(t.id);
        const int b0 = int(r.range(0, 12)), b1 = b0 + int(r.range(1, 8));
        auto sb = selectBars(tl, c, b0, b1, sub);
        CHECK(sb.ok());
        CHECK(sb.value() == oracle(c, c.timeMap.barToTick(b0), c.timeMap.barToTick(b1), sub, tl.fingerprint()));
        const Tick t0 = r.range(0, 2000), t1 = t0 + r.range(1, 2000);
        auto st = selectTicks(tl, c, t0, t1, sub);
        CHECK(st.ok());
        CHECK(st.value() == oracle(c, t0, t1, sub, tl.fingerprint()));
        for (std::size_t i = 0; i < c.sections.size(); ++i) {
            auto ss = selectSectionRange(tl, c, i, sub);
            CHECK(ss.ok());
            CHECK(ss.value() == oracle(c, tl.sections()[i].begin, tl.sections()[i].end, sub, tl.fingerprint()));
        }
    }
    return 0;
}

int sharedAndDraw() {
    Composition c = fixture();
    auto tl = Timeline::build(c).take();
    SharedSelection sel;
    int calls = 0;
    sel.subscribe([&](const SharedSelection&) { ++calls; });
    auto s = selectBars(tl, c, 4, 8, {11}).take();
    CHECK(sel.setRange(s) && calls == 1);
    CHECK(!sel.setRange(s) && calls == 1);
    CHECK(sel.range().has_value() && *sel.range() == s);
    CHECK(sel.clearRange() && calls == 2);
    CHECK(!sel.clearRange() && calls == 2);
    // visible scope band: marker row + the scoped lane only, exact x
    auto sc = roll::Scene::build(c).take();
    TimelineLayout l;
    l.width = 900;
    l.height = 22 + 28 * 4;
    roll::Viewport vp;
    vp.zoom = {1, 40};
    TimelineFrame f;
    f.timeline = &tl;
    f.scene = &sc;
    f.range = &s;
    f.rangeText = scopeText(s, tl);
    const auto dl = buildTimelineDrawList(f, l, vp, timelineTheme(roll::TrackPalette::builtin(), roll::Theme::Light));
    const auto cv = l.canvasViewport(vp);
    const roll::PixelRect band = rangeBand(s, cv);
    CHECK(band.x == cv.xOfTick(s.begin) && band.w == std::max<std::int64_t>(1, cv.xOfTick(s.end) - cv.xOfTick(s.begin)));
    std::vector<std::int64_t> rows;
    bool text = false;
    for (const auto& b : dl.batches) {
        if (b.layer == roll::DrawLayer::Selection)
            for (const auto& r : b.rects)
                if (r.x == band.x + l.headerWidth && r.w == band.w) rows.push_back(r.y);
        for (const auto& t : b.texts) {
            std::string tt = t.text;  // the label may be fitted with a trailing "..."
            if (tt.size() > 3 && tt.compare(tt.size() - 3, 3, "...") == 0) tt.resize(tt.size() - 3);
            text = text || (tt.size() >= 4 && f.rangeText.rfind(tt, 0) == 0);
        }
    }
    std::sort(rows.begin(), rows.end());
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
    CHECK((rows == std::vector<std::int64_t>{l.markerRowY(), laneTop(l, 1)}));
    CHECK(text);
    return 0;
}

}  // namespace

MG_TEST_MAIN(timeline_range_check) {
    if (fixed()) return 1;
    if (randomized()) return 1;
    if (sharedAndDraw()) return 1;
    std::printf("timeline_range_check: OK\n");
    return 0;
}
