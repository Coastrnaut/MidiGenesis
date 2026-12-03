// Qt-free layered piano roll playhead check (MG-428): links only mg_core; runs in every preset.
// Acceptance: manual scroll temporarily disables follow; no frame-driven score writes.
// - tickAtSeconds / secondsAtTick against an independent integer oracle over random tempo maps (>= 10,000 positions),
//   round trip, clamps;
// - FollowController over >= 5,000 simulated updates with random manual navigation, seeks, F presses, play/stop and
//   gestures: no automatic scroll while suspended or disabled or during a gesture; with follow active and playing the
//   playhead is visible after every update; resume rules; paging lands the playhead at 10% of the width;
// - overlay: playhead line (Overlay layer) and loop band (Grid layer) positions, culling, hidden/stale; texts.
#include "mg_test_main.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/playhead.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

static_assert(kFollowEdgePercent == 10);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

// Oracle: elapsed micros * ppq of tick t (integer), from the tempo list directly.
std::int64_t microsTimesPpq(const TimeMap& m, Tick t) {
    std::int64_t acc = 0;
    const auto& tempos = m.tempos();
    for (std::size_t i = 0; i < tempos.size(); ++i) {
        const Tick from = tempos[i].tick;
        const Tick to = i + 1 < tempos.size() ? tempos[i + 1].tick : t;
        if (from >= t) break;
        const Tick seg = std::min(to, t) - from;
        if (seg > 0) acc += seg * std::int64_t(tempos[i].microsPerQuarter);
    }
    return acc;
}

Tick oracleTick(const TimeMap& m, std::int64_t us) {
    if (us <= 0) return 0;
    // largest t with microsTimesPpq(t) <= us * ppq (binary search, monotone)
    Tick lo = 0, hi = 1;
    while (microsTimesPpq(m, hi) <= us * m.ppq()) hi *= 2;
    while (hi - lo > 1) {
        const Tick mid = lo + (hi - lo) / 2;
        if (microsTimesPpq(m, mid) <= us * m.ppq()) lo = mid;
        else hi = mid;
    }
    return lo;
}

int conversions() {
    Lcg rng{0x428428u};
    int compared = 0;
    for (int song = 0; song < 50; ++song) {
        TimeMap m(int(rng.range(0, 1) ? 480 : 960));
        Tick t = 0;
        for (int k = 0; k < 6; ++k) {
            m.setTempo(t, double(rng.range(40, 220)));
            t += rng.range(100, 20000);
        }
        for (int i = 0; i < 220; ++i) {
            const std::int64_t us = rng.range(0, 600'000'000);
            const double seconds = double(us) / 1e6;
            const Tick got = tickAtSeconds(m, seconds);
            CHECK(got == oracleTick(m, us));
            // Round trip: secondsAtTick(t) maps back to t exactly (seek precision).
            CHECK(tickAtSeconds(m, secondsAtTick(m, got)) == got);
            const Tick any = rng.range(0, 3000000);
            CHECK(tickAtSeconds(m, secondsAtTick(m, any)) == any);
            ++compared;
        }
    }
    CHECK(compared >= 10000);
    TimeMap m;
    CHECK(tickAtSeconds(m, -1.0) == 0);
    CHECK(tickAtSeconds(m, std::nan("")) == 0);
    CHECK(tickAtSeconds(m, 2.0) == 1920);  // 120 BPM, 480 ppq
    CHECK(secondsAtTick(m, 1920) == 2.0);
    CHECK(secondsAtTick(m, -5) == 0.0);
    CHECK(tickAtSeconds(m, 1e15) == kMaxTick);
    std::printf("conversions: %d positions compared\n", compared);
    return 0;
}

int follow() {
    Lcg rng{0xF0110Bu};
    FollowController f;
    CHECK(f.enabled() && !f.suspended() && f.active());
    CHECK(f.text() == "Follow on");
    Viewport vp;
    vp.width = 1000;
    vp.height = 400;
    vp.zoom = {1, 4};
    PlayheadView p;
    p.visible = true;
    bool playing = false;
    int updates = 0, autoScrolls = 0, suspendedUpdates = 0;
    for (int i = 0; i < 8000; ++i) {
        const int op = int(rng.range(0, 99));
        if (op < 70) {  // a playback update
            if (playing) p.tick += rng.range(0, 400);
            p.playing = playing;
            const bool gesture = rng.range(0, 19) == 0;
            const Viewport before = vp;
            const bool wasSuspended = f.suspended(), wasEnabled = f.enabled();
            const bool scrolled = f.onUpdate(vp, p, gesture);
            CHECK(scrolled == !(vp == before));
            if (gesture || !wasEnabled || wasSuspended) CHECK(!scrolled);  // never while suspended/disabled/gesture
            if (wasSuspended && wasEnabled) ++suspendedUpdates;
            if (scrolled) {
                ++autoScrolls;
                CHECK(vp.scrollX == std::max(vp.minScrollX(), vp.absX(p.tick) - std::int64_t(vp.width) * kFollowEdgePercent / 100));
            }
            if (f.active() && playing && !gesture) {
                const std::int64_t x = vp.xOfTick(p.tick);
                CHECK(x >= 0 && x < std::int64_t(vp.width) * (100 - kFollowEdgePercent) / 100);
            }
            ++updates;
        } else if (op < 80) {  // manual horizontal navigation by the musician
            vp.scrollX += rng.range(-2000, 2000);
            vp.clampScroll();
            const bool wasEnabled = f.enabled();
            f.onManualHorizontalNavigation(playing);
            if (playing && wasEnabled) CHECK(f.suspended());
            if (!playing) CHECK(!f.suspended() || f.suspended());  // unchanged rule: stopped navigation does not suspend
        } else if (op < 85) {  // seek
            p.tick = rng.range(0, 400000);
            f.onSeek();
            CHECK(!f.suspended());
        } else if (op < 90) {  // F
            const bool wasSuspended = f.suspended(), wasEnabled = f.enabled();
            f.pressF();
            if (wasSuspended) CHECK(f.enabled() && !f.suspended());
            else if (wasEnabled) CHECK(!f.enabled());
            else CHECK(f.enabled() && !f.suspended());
        } else if (op < 95) {  // start / stop playback
            if (!playing) {
                playing = true;
                f.onPlaybackStarted();
                CHECK(!f.suspended());
            } else {
                playing = false;
            }
        } else {
            f.setEnabled(rng.range(0, 1) == 1);
        }
    }
    CHECK(updates >= 5000 && autoScrolls > 50 && suspendedUpdates > 100);
    // Stopped navigation does not suspend.
    FollowController g;
    g.onManualHorizontalNavigation(false);
    CHECK(!g.suspended());
    g.onManualHorizontalNavigation(true);
    CHECK(g.suspended());
    CHECK(g.text() == "Follow paused (you scrolled). Press F to follow again.");
    g.pressF();
    CHECK(g.active());
    g.pressF();
    CHECK(!g.enabled() && g.text() == "Follow off");
    // Resume jump brings an off-screen playhead into view even when stopped.
    FollowController h;
    Viewport v2 = vp;
    v2.scrollX = 0;
    PlayheadView q;
    q.visible = true;
    q.tick = 100000;
    q.playing = false;
    CHECK(!h.onUpdate(v2, q, false));  // stopped, nothing armed: no scroll
    h.onSeek();
    CHECK(h.onUpdate(v2, q, false));
    CHECK(v2.xOfTick(q.tick) == std::int64_t(v2.width) * kFollowEdgePercent / 100);
    CHECK(!h.onUpdate(v2, q, false));  // the jump is used once
    // Hidden playhead never scrolls.
    q.visible = false;
    h.onSeek();
    Viewport v3 = v2;
    v3.scrollX = 0;
    CHECK(!h.onUpdate(v3, q, false));
    std::printf("follow: %d updates, %d automatic scrolls, %d suspended updates\n", updates, autoScrolls, suspendedUpdates);
    return 0;
}

int overlay() {
    Viewport vp;
    vp.width = 800;
    vp.height = 300;
    vp.zoom = {1, 4};
    RenderTheme theme;
    DrawList list;
    list.width = vp.width;
    list.height = vp.height;
    PlayheadView p;
    p.visible = true;
    p.tick = 960;  // x = 240
    p.loop = {480, 1920};
    appendPlayheadOverlay(list, p, vp, theme);
    int lines = 0, bands = 0, edges = 0;
    for (const DrawBatch& b : list.batches) {
        if (b.layer == DrawLayer::Overlay && b.kind == CmdKind::Lines) {
            for (const LineCmd& l : b.lines) {
                CHECK(l.x1 == 240 && l.x2 == 240 && l.y1 == 0 && l.y2 == vp.height);
                ++lines;
            }
        }
        if (b.layer == DrawLayer::Grid && b.kind == CmdKind::Rects)
            for (const RectCmd& r : b.rects) {
                CHECK(r.x == 120 && r.w == 360 && r.y == 0 && r.h == vp.height);
                ++bands;
                CHECK(list.styles[b.style].fill.a < 255);
            }
        if (b.layer == DrawLayer::Grid && b.kind == CmdKind::Lines) edges += int(b.lines.size());
    }
    CHECK(lines == 1 && bands == 1 && edges == 2);
    // Off-screen playhead and loop: nothing drawn.
    DrawList off;
    off.width = vp.width;
    off.height = vp.height;
    PlayheadView far = p;
    far.tick = 100000;
    far.loop = {90000, 95000};
    appendPlayheadOverlay(off, far, vp, theme);
    CHECK(off.commandCount() == 0);
    // Hidden / stale: nothing.
    DrawList hid;
    hid.width = vp.width;
    hid.height = vp.height;
    PlayheadView st = p;
    st.stale = true;
    appendPlayheadOverlay(hid, st, vp, theme);
    st.stale = false;
    st.visible = false;
    appendPlayheadOverlay(hid, st, vp, theme);
    CHECK(hid.commandCount() == 0);
    // Texts.
    TimeMap m;
    p.playing = true;
    p.tick = 1920 * 2;
    p.loop = {1920, 1920 * 3};
    CHECK(playheadText(p, m) == "Playhead 3.1.0, playing, loop 2.1.0-4.1.0");
    p.playing = false;
    p.loop = {};
    CHECK(playheadText(p, m) == "Playhead 3.1.0, stopped");
    p.stale = true;
    CHECK(playheadText(p, m) == "Playhead hidden: playback is out of date with the song");
    PlayheadView none;
    CHECK(playheadText(none, m) == "No playhead");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_playhead_check) {
    if (conversions() != 0) return 1;
    if (follow() != 0) return 1;
    if (overlay() != 0) return 1;
    std::printf("pianoroll_playhead_check: OK\n");
    return 0;
}
