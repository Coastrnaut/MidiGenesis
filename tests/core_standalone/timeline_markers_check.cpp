// Qt-free section marker check (MG-433): links only mg_core and runs in every preset incl. core-only.
// Kind table; exact microsecond times against a tick-by-tick oracle (fixed and randomized tempo/meter maps); marker
// ticks equal MG-432 bar boundaries; tempo/meter changes inside a section; description text; refusals; every-pixel
// click oracle at several zoom/scroll states (overlaps, sub-pixel markers, gaps); keyboard order; draw list geometry
// equals the hit geometry; the song is byte-identical.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/timeline/markers.h"
#include "midigenesis/timeline/render.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::tl;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

// Independent oracle: cum[t] = sum over ticks u < t of the tempo in force at u (microseconds per quarter).
std::vector<std::int64_t> cumulative(const TimeMap& tm, Tick T) {
    std::vector<std::int64_t> cum(static_cast<std::size_t>(T) + 1, 0);
    for (Tick u = 0; u < T; ++u) {
        std::int64_t mpq = 500000;
        for (const auto& tc : tm.tempos())
            if (tc.tick <= u) mpq = tc.microsPerQuarter;
        cum[std::size_t(u) + 1] = cum[std::size_t(u)] + mpq;
    }
    return cum;
}

int kinds() {
    struct K { const char* w; SectionKind k; };
    const K table[] = {{"intro", SectionKind::Intro}, {"Introduction", SectionKind::Intro}, {"build", SectionKind::Build},
                       {"BUILDUP", SectionKind::Build}, {"build-up", SectionKind::Build}, {"riser", SectionKind::Build},
                       {"prechorus", SectionKind::Build}, {"Pre-Chorus", SectionKind::Build}, {"theme", SectionKind::Theme},
                       {"verse", SectionKind::Theme}, {"Chorus", SectionKind::Theme}, {"hook", SectionKind::Theme},
                       {"A", SectionKind::Theme}, {"b", SectionKind::Theme}, {"break", SectionKind::Break},
                       {"breakdown", SectionKind::Break}, {"Bridge", SectionKind::Break}, {"interlude", SectionKind::Break},
                       {"climax", SectionKind::Climax}, {"DROP", SectionKind::Climax}, {"peak", SectionKind::Climax},
                       {"outro", SectionKind::Outro}, {"Ending", SectionKind::Outro}, {"coda", SectionKind::Outro},
                       {"", SectionKind::Custom}, {"custom", SectionKind::Custom}, {"solo", SectionKind::Custom},
                       {"intro ", SectionKind::Custom}, {"c", SectionKind::Custom}, {"verse2", SectionKind::Custom},
                       {"bridge-x", SectionKind::Custom}};
    for (const auto& e : table) CHECK(sectionKindOf(e.w) == e.k);
    CHECK(sectionKindName(SectionKind::Intro) == "intro" && sectionKindName(SectionKind::Build) == "build" &&
          sectionKindName(SectionKind::Theme) == "theme" && sectionKindName(SectionKind::Break) == "break" &&
          sectionKindName(SectionKind::Climax) == "climax" && sectionKindName(SectionKind::Outro) == "outro" &&
          sectionKindName(SectionKind::Custom) == "custom");
    CHECK(formatMicros(0) == "0:00.000");
    CHECK(formatMicros(61'234'999) == "1:01.234");
    CHECK(formatMicros(600'000'000) == "10:00.000");
    return 0;
}

Composition fixture() {
    Composition c;
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 120.0);
    c.timeMap.setTempoMicros(4 * 1920 + 960, 400000);  // inside "build" (bar 4 + 2 beats)
    c.timeMap.setTempoMicros(8 * 1920, 600000);        // exactly at the start of "theme" (bar 8)
    c.timeMap.setMeter(12, 3, 4);                      // at the start of "break"
    c.sections = {Section{"Intro A", "intro", 0, 4, 0.3, 0.3, false}, Section{"Rise", "build", 4, 4, 0.5, 0.5, true},
                  Section{"Main", "Chorus", 8, 4, 0.8, 0.6, false}, Section{"Air", "breakdown", 12, 2, 0.2, 0.2, false},
                  Section{"Odd", "weird", 15, 1, 0.5, 0.5, false}};
    Track t;
    t.id = 1;
    Note n;
    n.id = 2;
    n.start = 0;
    n.duration = 100;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    c.nextId = 3;
    return c;
}

int compareMarkers(const Composition& c, const Timeline& tl, const std::vector<SectionMarker>& ms) {
    CHECK(ms.size() == tl.sections().size());
    Tick maxEnd = 1;
    for (const auto& s : tl.sections()) maxEnd = std::max(maxEnd, s.end);
    const auto cum = cumulative(c.timeMap, maxEnd);
    const std::int64_t ppq = c.timeMap.ppq();
    for (std::size_t i = 0; i < ms.size(); ++i) {
        const auto& m = ms[i];
        const auto& e = tl.sections()[i];
        CHECK(m.section == i && m.key == e.key && m.label == e.label && m.type == e.type && m.locked == e.locked);
        CHECK(m.begin == e.begin && m.end == e.end);
        CHECK(m.begin == c.timeMap.barToTick(c.sections[i].startBar));
        CHECK(m.firstBar == c.sections[i].startBar && m.bars == c.sections[i].bars);
        CHECK(m.kind == sectionKindOf(c.sections[i].type));
        CHECK(m.beginMicros == cum[std::size_t(m.begin)] / ppq);
        CHECK(m.endMicros == cum[std::size_t(m.end)] / ppq);
        // tempo and meter at begin; changes strictly inside
        std::uint32_t mpq = 500000;
        for (const auto& tc : c.timeMap.tempos())
            if (tc.tick <= m.begin) mpq = tc.microsPerQuarter;
        CHECK(m.microsPerQuarter == mpq);
        const MeterChange mc = c.timeMap.meterAtBar(m.firstBar);
        CHECK(m.meterNum == mc.numerator && m.meterDen == mc.denominator);
        std::vector<Tick> ins;
        for (const auto& tc : c.timeMap.tempos())
            if (tc.tick > m.begin && tc.tick < m.end) ins.push_back(tc.tick);
        CHECK(m.tempoChangesInside.size() == ins.size());
        for (std::size_t k = 0; k < ins.size(); ++k) CHECK(m.tempoChangesInside[k].tick == ins[k]);
        std::size_t mins = 0;
        for (const auto& mcc : c.timeMap.meters()) {
            const Tick bt = c.timeMap.barToTick(mcc.bar);
            if (bt > m.begin && bt < m.end) ++mins;
        }
        CHECK(m.meterChangesInside.size() == mins);
        CHECK(m.description.find("'" + m.label + "'") != std::string::npos);
        CHECK(m.description.find("bars " + std::to_string(m.firstBar + 1) + "-" + std::to_string(m.firstBar + m.bars)) != std::string::npos);
        CHECK(m.description.find("starts " + formatMicros(m.beginMicros)) != std::string::npos);
        CHECK(m.description.find("lasts " + formatMicros(m.endMicros - m.beginMicros)) != std::string::npos);
        CHECK((m.description.find(", locked") != std::string::npos) == m.locked);
    }
    return 0;
}

int fixedMarkers() {
    Composition c = fixture();
    const std::string before = toJson(c).dump();
    auto tl = Timeline::build(c).take();
    auto mr = buildMarkers(tl);
    CHECK(mr.ok());
    const auto& ms = mr.value();
    CHECK(compareMarkers(c, tl, ms) == 0);
    CHECK(toJson(c).dump() == before);
    // hand-computed: intro 4 bars at 120 BPM = 8 s; build: 2 beats at 0.5 s then 14 beats at 0.4 s = 6.6 s
    CHECK(ms[0].beginMicros == 0 && ms[0].endMicros == 8'000'000);
    CHECK(ms[1].endMicros - ms[1].beginMicros == 2 * 500000 + 14 * 400000);
    CHECK(ms[1].tempoChangesInside.size() == 1 && ms[1].tempoChangesInside[0].microsPerQuarter == 400000);
    CHECK(ms[2].tempoChangesInside.empty() && ms[2].microsPerQuarter == 600000);  // change at begin belongs here
    CHECK(ms[2].kind == SectionKind::Theme && ms[3].kind == SectionKind::Break && ms[4].kind == SectionKind::Custom);
    CHECK(ms[3].meterNum == 3 && ms[3].meterDen == 4 && ms[3].end - ms[3].begin == 2 * 1440);
    CHECK(ms[1].description == "Build 'Rise' (build), bars 5-8 (4 bars), starts 0:08.000, lasts 0:06.600, locked");
    CHECK(ms[4].description.rfind("Custom 'Odd' (weird), bars 16-16 (1 bar), ", 0) == 0);
    // refusals
    CHECK(!exactMicros(c.timeMap, -1).ok() && exactMicros(c.timeMap, -1).error().code == "timeline.tick_range");
    TimeMap slow(1);
    slow.setTempoMicros(0, 16'000'000);
    auto ov = exactMicros(slow, roll::kMaxTick);  // 2^40 x 1.6e7 > 2^63
    CHECK(!ov.ok() && ov.error().code == "timeline.time_overflow");
    CHECK(exactMicros(slow, 1000).value() == 16'000'000'000LL);
    // no sections
    Composition e;
    auto et = Timeline::build(e).take();
    CHECK(buildMarkers(et).value().empty());
    return 0;
}

Composition randomSong(std::uint64_t seed) {
    Lcg r{seed * 7919 + 3};
    Composition c;
    c.timeMap = TimeMap(int(r.range(1, 4)) * 12);
    for (int i = int(r.range(0, 3)); i > 0; --i) {
        const int dens[] = {2, 4, 8, 16};
        c.timeMap.setMeter(int(r.range(1, 20)), int(r.range(1, 9)), dens[r.range(0, 3)]);
    }
    for (int i = int(r.range(0, 5)); i > 0; --i)
        c.timeMap.setTempoMicros(r.range(0, 2000), std::uint32_t(r.range(200000, 1500000)));
    for (int i = int(r.range(0, 6)); i > 0; --i)
        c.sections.push_back(Section{"s" + std::to_string(i), r.range(0, 1) ? "drop" : "x", int(r.range(0, 24)), int(r.range(1, 6)), 0.5, 0.5, r.range(0, 3) == 0});
    return c;
}

// Every pixel column: the hit equals a brute-force scan of the drawn rectangles; a hit's column lies in its range.
int hitOracle(const std::vector<SectionMarker>& ms, const roll::Viewport& vp) {
    for (std::int64_t x = -8; x < vp.width + 8; ++x) {
        std::optional<std::size_t> best;
        for (std::size_t i = 0; i < ms.size(); ++i) {
            if (!markerRect(ms[i], vp, 0, 10).contains(x, 0)) continue;
            if (!best || ms[i].begin > ms[*best].begin || (ms[i].begin == ms[*best].begin && i > *best)) best = i;
        }
        auto h = markerAt(ms, vp, x);
        CHECK(h.has_value() == best.has_value());
        if (!h) continue;
        CHECK(h->section == *best && h->begin == ms[*best].begin && h->end == ms[*best].end && h->key == ms[*best].key);
        const std::int64_t x0 = vp.xOfTick(h->begin), x1 = vp.xOfTick(h->end);
        CHECK(x0 <= x && (x < x1 || x == x0));
    }
    return 0;
}

int clicks() {
    Composition c = fixture();
    c.sections.push_back(Section{"Over", "climax", 9, 2, 0.5, 0.5, false});  // overlaps "Main"
    c.sections.push_back(Section{"Tiny", "outro", 17, 1, 0.5, 0.5, false});
    auto tl = Timeline::build(c).take();
    const auto ms = buildMarkers(tl).take();
    struct V { std::int64_t num, den, scroll; };
    const V views[] = {{1, 4, 0}, {1, 16, -30}, {1, 64, 0}, {1, 1000, 0}, {3, 7, 2000}, {1, 3000, -5}, {1, 2, 9000}};
    for (const auto& v : views) {
        roll::Viewport vp;
        vp.width = 640;
        vp.zoom = {v.num, v.den};
        vp.scrollX = v.scroll;
        CHECK(hitOracle(ms, vp) == 0);
    }
    // overlap resolves to the later-starting marker; tiny marker still hittable when sub-pixel
    roll::Viewport vp;
    vp.width = 640;
    vp.zoom = {1, 64};
    const std::int64_t xo = vp.xOfTick(c.timeMap.barToTick(9)) + 2;
    CHECK(markerAt(ms, vp, xo)->key == ms[5].key);
    roll::Viewport far = vp;
    far.zoom = {1, 3000};
    const std::int64_t xt = far.xOfTick(ms[6].begin);
    auto ht = markerAt(ms, far, xt);
    CHECK(ht && ht->section == 6);
    // gap between "Air" (ends bar 14) and "Odd" (bar 15): no hit
    const std::int64_t xg = vp.xOfTick(c.timeMap.barToTick(14)) + 1;
    CHECK(!markerAt(ms, vp, xg).has_value());
    CHECK(!markerAt(ms, vp, -1).has_value());
    // keyboard order: time order, not index order
    std::vector<std::size_t> seen;
    std::optional<std::size_t> cur;
    while ((cur = adjacentMarker(ms, cur, +1))) seen.push_back(*cur);
    CHECK((seen == std::vector<std::size_t>{0, 1, 2, 5, 3, 4, 6}));
    CHECK(adjacentMarker(ms, std::nullopt, -1) == std::optional<std::size_t>(6));
    CHECK(adjacentMarker(ms, std::size_t(0), -1) == std::nullopt);
    CHECK(adjacentMarker(ms, std::size_t(5), -1) == std::optional<std::size_t>(2));
    CHECK((markerDrawOrder(ms) == std::vector<std::size_t>{0, 1, 2, 5, 3, 4, 6}));
    return 0;
}

int randomized() {
    for (std::uint64_t seed = 1; seed <= 250; ++seed) {
        Composition c = randomSong(seed);
        auto tl = Timeline::build(c);
        CHECK(tl.ok());
        auto ms = buildMarkers(tl.value());
        CHECK(ms.ok());
        if (compareMarkers(c, tl.value(), ms.value()) != 0) { std::fprintf(stderr, "seed %llu\n", (unsigned long long)seed); return 1; }
        for (Tick t = 0; t < 1500; t += 37) {  // exactMicros on arbitrary ticks
            const auto cum = cumulative(c.timeMap, t);
            CHECK(exactMicros(c.timeMap, t).value() == cum[std::size_t(t)] / c.timeMap.ppq());
        }
        roll::Viewport vp;
        vp.width = 300;
        vp.zoom = {1, std::int64_t(1 + seed % 9)};
        if (hitOracle(ms.value(), vp) != 0) { std::fprintf(stderr, "hit seed %llu\n", (unsigned long long)seed); return 1; }
    }
    return 0;
}

int drawList() {
    Composition c = fixture();
    auto tl = Timeline::build(c).take();
    const auto ms = buildMarkers(tl).take();
    TimelineLayout l;
    l.width = 760;
    l.height = 120;
    roll::Viewport vp;
    vp.zoom = {1, 32};
    vp.scrollX = 10;
    const roll::Viewport cv = l.canvasViewport(vp);
    CHECK(cv.width == 640 && cv.height == 120 && cv.zoom == vp.zoom && cv.scrollX == 10);
    TimelineFrame f;
    f.timeline = &tl;
    f.markers = &ms;
    f.focusedMarker = 2;
    const TimelineTheme th = timelineTheme(roll::TrackPalette::builtin(), roll::Theme::Light);
    const auto dl = buildTimelineDrawList(f, l, vp, th);
    CHECK(dl.width == 760 && dl.height == 120);
    CHECK(buildTimelineDrawList(f, l, vp, th).digest() == dl.digest());  // deterministic
    // marker rectangles (Active layer) in draw order equal the hit geometry shifted by the header width
    std::vector<roll::RectCmd> got;
    std::vector<roll::DrawStyle> styles;
    bool focusOutline = false, noLabelOverflow = true;
    for (const auto& b : dl.batches) {
        if (b.layer == roll::DrawLayer::Active)
            for (const auto& r : b.rects) { got.push_back(r); styles.push_back(dl.styles[b.style]); }
        if (b.layer == roll::DrawLayer::Selection && dl.styles[b.style].outline == roll::Outline::Thick) focusOutline = true;
        if (b.layer == roll::DrawLayer::Label)
            for (const auto& t : b.texts)
                if (t.text != "Sections" && t.y < l.lanesY())  // marker-row labels only (row header and lane headers excepted)
                    noLabelOverflow = noLabelOverflow && t.x >= l.headerWidth - 1;
    }
    const auto order = markerDrawOrder(ms);
    std::vector<roll::RectCmd> want;
    for (std::size_t i : order) {
        roll::PixelRect r = markerRect(ms[i], cv, l.markerRowY(), l.markerRowHeight - 1);  // last row pixel is the separator
        const std::int64_t x0 = std::max<std::int64_t>(r.x, -1), x1 = std::min<std::int64_t>(r.x + r.w, cv.width + 1);
        if (x1 <= x0) continue;
        want.push_back({std::int32_t(x0 + l.headerWidth), std::int32_t(r.y), std::int32_t(x1 - x0), std::int32_t(r.h), 0});
    }
    CHECK(got == want);
    for (std::size_t k = 0; k < order.size() && k < styles.size(); ++k)
        CHECK((styles[k].outline == roll::Outline::Dashed) == ms[order[k]].locked);
    CHECK(focusOutline && noLabelOverflow);
    CHECK(fitLabel("abcdefghijklmnop", 23).empty());
    CHECK(fitLabel("abcdefghijklmnop", 70) == "abcdefg...");
    CHECK(fitLabel("abc", 200) == "abc");
    CHECK(markerLabel(ms[1]) == "Rise (build, 4 bars)");
    // no sections: the row says so
    Composition e;
    auto et = Timeline::build(e).take();
    std::vector<SectionMarker> none;
    TimelineFrame fe;
    fe.timeline = &et;
    fe.markers = &none;
    const auto de = buildTimelineDrawList(fe, l, vp, th);
    bool said = false;
    for (const auto& b : de.batches)
        for (const auto& t : b.texts) said = said || t.text == "No sections";
    CHECK(said);
    return 0;
}

}  // namespace

MG_TEST_MAIN(timeline_markers_check) {
    if (kinds()) return 1;
    if (fixedMarkers()) return 1;
    if (clicks()) return 1;
    if (randomized()) return 1;
    if (drawList()) return 1;
    std::printf("timeline_markers_check: OK\n");
    return 0;
}
