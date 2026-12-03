// Qt-free layered piano roll scale and chord guides check (MG-425): links only mg_core; runs in every preset.
// Acceptance: variable harmony and colour-independent markings; disable option.
// - fixed examples: C major then A minor from bar 3; Dm7 G7 Cmaj7; unknown scale;
// - randomized >= 1,000 songs with key changes and chord progressions on random viewports: the marked (row, column)
//   grid of each guide kind equals an independent per-column reference (key and chord in force at the column's tick);
// - every guide batch is patterned (dots / diagonal) or outlined; every visible region has its text label;
// - settings off -> the draw list is identical (digest) to the plain one; on -> note rectangles unchanged.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/guides.h"
#include "midigenesis/theory/theory.h"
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

RenderTheme theme() {
    RenderTheme th;
    th.trackColor = [](StableId) { return Rgba{40, 90, 160, 255}; };
    return th;
}

ChordEvent chord(Tick start, Tick dur, int root, std::vector<int> pcs, std::string sym) {
    ChordEvent c;
    c.start = start;
    c.duration = dur;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    c.symbol = std::move(sym);
    return c;
}

int fixed() {
    Composition c;
    c.key = {0, "major"};
    c.keyChanges = {{3, {9, "minor"}}};
    c.chords = {chord(0, 1920, 2, {2, 5, 9, 0}, "Dm7"), chord(1920, 1920, 7, {7, 11, 2, 5}, "G7"), chord(3840, 1920, 0, {0, 4, 7, 11}, "Cmaj7")};
    const auto regions = harmonyRegions(c);
    std::vector<GuideRegion> scales, chords;
    for (const auto& r : regions) (r.kind == GuideKind::Scale ? scales : chords).push_back(r);
    CHECK(scales.size() == 2 && chords.size() == 3);
    CHECK(scales[0].start == 0 && scales[0].end == 5760 && scales[0].emphasis == 0 && scales[0].label == "C major" && scales[0].known);
    CHECK((scales[0].pitchClasses == std::vector<int>{0, 2, 4, 5, 7, 9, 11}));
    CHECK(scales[1].start == 5760 && scales[1].end == kMaxTick && scales[1].emphasis == 9 && scales[1].label == "A minor");
    CHECK((scales[1].pitchClasses == std::vector<int>{0, 2, 4, 5, 7, 9, 11}));
    CHECK(chords[0].label == "Dm7" && chords[0].emphasis == 2 && (chords[0].pitchClasses == std::vector<int>{0, 2, 5, 9}));
    CHECK(chords[2].start == 3840 && chords[2].end == 5760);
    GuideSettings on;
    CHECK(describeGuides(regions, on, 100) == "Guides: key C major; chord Dm7 (C D F A).");
    CHECK(describeGuides(regions, on, 6000) == "Guides: key A minor; no chord.");
    GuideSettings off{false, false};
    CHECK(describeGuides(regions, off, 100) == "Guides off.");
    GuideSettings scaleOnly{true, false};
    CHECK(describeGuides(regions, scaleOnly, 100) == "Guides: key C major.");
    // Unknown scale: no marked classes, stated in the description.
    Composition u;
    u.key = {2, "no_such_scale"};
    const auto ur = harmonyRegions(u);
    CHECK(ur.size() == 1 && !ur[0].known && ur[0].pitchClasses.empty());
    CHECK(describeGuides(ur, on, 0) == "Guides: key D no_such_scale (unknown scale); no chord.");
    // Overlapping and zero-length chords: the later start replaces the earlier one; zero length ignored.
    Composition o;
    o.chords = {chord(0, 1000, 0, {0, 4, 7}, "C"), chord(200, 100, 5, {5, 9, 0}, "F"), chord(500, 0, 7, {7}, "G")};
    std::vector<GuideRegion> oc;
    for (const auto& r : harmonyRegions(o))
        if (r.kind == GuideKind::Chord) oc.push_back(r);
    CHECK(oc.size() == 2 && oc[0].end == 200 && oc[1].start == 200 && oc[1].end == 300);
    // Chord without classes: root only.
    Composition r;
    r.chords = {chord(0, 480, 4, {}, "")};
    for (const auto& g : harmonyRegions(r))
        if (g.kind == GuideKind::Chord) CHECK((g.pitchClasses == std::vector<int>{4}) && g.label == "E");
    std::puts("fixed: OK");
    return 0;
}

struct Oracle {
    const Composition& c;
    // Key in force at tick t (later change at the same bar wins).
    std::pair<int, std::vector<int>> scaleAt(Tick t) const {
        KeySignature k = c.key;
        int bestBar = -1;
        for (const auto& kc : c.keyChanges)
            if (c.timeMap.barToTick(kc.bar) <= t && kc.bar >= bestBar) {
                bestBar = kc.bar;
                k = kc.key;
            }
        auto s = theory::findScale(k.scale);
        if (!s.ok()) return {-1, {}};
        return {k.tonic, theory::scalePitchClasses(k.tonic, s.value())};
    }
    std::pair<int, std::vector<int>> chordAt(Tick t) const {
        const ChordEvent* best = nullptr;
        for (const auto& ch : c.chords)
            if (ch.duration > 0 && ch.start <= t && (!best || ch.start >= best->start)) best = &ch;
        // A zero-length chord does not truncate; the latest-starting chord with duration > 0 at or before t decides.
        if (!best || t >= best->start + best->duration) return {-1, {}};
        std::vector<int> pcs = best->pitchClasses;
        pcs.push_back(best->root);
        return {best->root, pcs};
    }
};

int randomized() {
    Lcg rng{0x425};
    const auto& names = theory::builtinScales();
    int songs = 0, cells = 0, labels = 0;
    for (; songs < 1000; ++songs) {
        Composition c;
        fxTrack(c, "A");
        c.tracks[0].notes = {fxNote(c, Tick(rng.range(0, 20)) * 120, 240, int(rng.range(50, 80)))};
        if (rng.range(0, 1)) c.timeMap.setMeter(int(rng.range(1, 4)), int(rng.range(2, 7)), rng.range(0, 1) ? 4 : 8);
        c.key = {int(rng.range(0, 11)), names[std::size_t(rng.range(0, std::int64_t(names.size()) - 1))].name};
        for (int i = 0, k = int(rng.range(0, 3)); i < k; ++i)
            c.keyChanges.push_back({int(rng.range(0, 8)),
                                    {int(rng.range(0, 11)), rng.range(0, 9) == 0 ? std::string("bogus")
                                                                                 : names[std::size_t(rng.range(0, std::int64_t(names.size()) - 1))].name}});
        std::stable_sort(c.keyChanges.begin(), c.keyChanges.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
        Tick t = Tick(rng.range(0, 3)) * 240;
        for (int i = 0, k = int(rng.range(0, 8)); i < k; ++i) {
            std::vector<int> pcs;
            for (int j = 0, n = int(rng.range(0, 4)); j < n; ++j) pcs.push_back(int(rng.range(0, 11)));
            c.chords.push_back(chord(t, Tick(rng.range(0, 8)) * 240, int(rng.range(0, 11)), pcs, "X" + std::to_string(i)));
            t += Tick(rng.range(-2, 8)) * 240;
            t = std::max<Tick>(0, t);
        }
        std::stable_sort(c.chords.begin(), c.chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
        const Scene sc = Scene::build(c).value();
        const LayerOrder order = LayerOrder::fromScene(sc);
        Viewport vp;
        vp.width = int(rng.range(60, 300));
        vp.height = int(rng.range(40, 200));
        vp.rowHeight = int(rng.range(3, 12));
        vp.zoom = {1, std::int64_t(rng.range(1, 32))};
        vp.scrollX = rng.range(0, 400);
        vp.scrollY = rng.range(0, 127 * vp.rowHeight - vp.height > 0 ? 127 * vp.rowHeight - vp.height : 0);
        const GuideSettings settings{rng.range(0, 3) != 0, rng.range(0, 3) != 0};
        const auto regions = harmonyRegions(c);
        const DrawList layer = guideLayer(regions, settings, vp, theme());
        // Colour-independent cues and grids.
        std::vector<std::vector<char>> grid[2];
        for (auto& g : grid) g.assign(std::size_t(vp.height), std::vector<char>(std::size_t(vp.width), 0));
        std::set<std::string> texts;
        for (const auto& b : layer.batches) {
            const DrawStyle& st = layer.styles[b.style];
            if (b.kind == CmdKind::Texts) {
                CHECK(b.layer == DrawLayer::Label);
                for (const auto& tx : b.texts) texts.insert(tx.text);
                continue;
            }
            CHECK(b.layer == DrawLayer::Background);
            CHECK(st.pattern != FillPattern::Solid || st.outline != Outline::None);  // never colour-only
            if (st.outline == Outline::Thick) continue;  // emphasis outlines: same rows as the fills
            const int kind = st.pattern == FillPattern::Dots ? 0 : st.pattern == FillPattern::Diagonal ? 1 : -1;
            CHECK(kind >= 0);
            for (const auto& r : b.rects) {
                CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= vp.width && r.y + r.h <= vp.height && r.w > 0 && r.h > 0);
                for (int y = r.y; y < r.y + r.h; ++y)
                    for (int x = r.x; x < r.x + r.w; ++x) grid[kind][std::size_t(y)][std::size_t(x)] = 1;
            }
        }
        const Oracle oracle{c};
        for (int x = 0; x < vp.width; ++x) {
            const Tick tx = vp.tickAtX(x);
            const auto sc0 = tx >= 0 ? oracle.scaleAt(tx) : std::pair<int, std::vector<int>>{-1, {}};
            const auto ch0 = tx >= 0 ? oracle.chordAt(tx) : std::pair<int, std::vector<int>>{-1, {}};
            for (int y = 0; y < vp.height; ++y) {
                const int p = vp.pitchAtY(y);
                const bool row = p >= 0 && p <= 127;
                const int pc = row ? p % 12 : -1;
                const bool wantScale = settings.scale && row && std::find(sc0.second.begin(), sc0.second.end(), pc) != sc0.second.end();
                const bool wantChord = settings.chord && row && std::find(ch0.second.begin(), ch0.second.end(), pc) != ch0.second.end();
                CHECK(bool(grid[0][std::size_t(y)][std::size_t(x)]) == wantScale);
                CHECK(bool(grid[1][std::size_t(y)][std::size_t(x)]) == wantChord);
                ++cells;
            }
        }
        // Every visible region has its label.
        for (const auto& r : regions) {
            const bool shown = r.kind == GuideKind::Scale ? settings.scale : settings.chord;
            const std::int64_t x0 = vp.xOfTick(r.start), x1 = r.end >= kMaxTick ? vp.width : vp.xOfTick(r.end);
            if (!shown || x1 <= 0 || x0 >= vp.width || x1 <= x0) continue;
            const std::string want = r.kind == GuideKind::Scale ? "Key: " + r.label : r.label;
            CHECK(texts.count(want) == 1);
            ++labels;
        }
        // Disable option and note identity.
        const DrawList base = buildDrawList(sc, order, vp, theme(), &c.timeMap);
        const DrawList off = withGuides(base, guideLayer(regions, GuideSettings{false, false}, vp, theme()));
        CHECK(off.digest() == base.digest());
        const DrawList on = withGuides(base, layer);
        CHECK(drawnNotes(on, sc) == drawnNotes(base, sc));
        CHECK(on.noteRectCount() == base.noteRectCount());
    }
    std::printf("randomized: %d songs, %d (row, column) cells compared per guide kind, %d region labels; 0 mismatches\n", songs, cells, labels);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_guides_check) {
    if (fixed() != 0) return 1;
    if (randomized() != 0) return 1;
    std::printf("pianoroll_guides_check: OK\n");
    return 0;
}
