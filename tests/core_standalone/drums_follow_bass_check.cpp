// MG-2073: drums follow the bass (opt-in ComposeRequest::drumsFollowBass, kicksFollowBass).
// Parts (argument), one per ledger test:
//   bass (backlog.cap_0477c.ac01_drums_conditioned_on_bass_chords, AC-5):
//     1. planted bar: bass on eighths 0, 3, 4 and a sixteenth off the grid; kicks on 0, 2, 6 -> kicks exactly on
//        0, 3, 4 (the off-grid bass onset gets none); hats untouched; a bar without bass onsets is unchanged;
//     2. a song (pop, humanize off) with drumsFollowBass: every kick in a bar with eighth-grid bass onsets is on such
//        an onset or the downbeat; kick-bass alignment (groove.kick_bass_alignment's raw, tolerance 30 ticks) is at
//        least 0.6 and higher than the same song without it; a note per changed section is reported;
//     3. without the switch two requests give equal notes (the existing route is untouched).
//   fill (backlog.cap_0477c.ac02_drum_fill_at_section_edges, AC-6):
//     4. in that song every tom (41, 43, 45, 47, 48, 50) lies in the last bar of a section, and every section that
//        has drums and is followed by another section has toms in its last bar.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: drums_follow_bass_check [part].
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

bool isKick(const Note& n) { return n.pitch == 35 || n.pitch == 36; }
bool isTom(const Note& n) { return n.pitch == 41 || n.pitch == 43 || n.pitch == 45 || n.pitch == 47 || n.pitch == 48 || n.pitch == 50; }

ComposeRequest request(bool follow) {
    ComposeRequest r;
    r.title = "Follow";
    r.preset = "pop";
    r.sections = {{"verse", "verse", 8, 0.6}, {"chorus", "chorus", 8, 0.8}, {"outro", "outro", 4, 0.5}};
    r.seed = 23;
    r.humanize = false;
    r.drumsFollowBass = follow;
    return r;
}

const Track* role(const Composition& c, TrackRole r) {
    for (const auto& t : c.tracks)
        if (t.role == r) return &t;
    return nullptr;
}

double alignment(const std::vector<Note>& drums, const std::vector<Note>& bass) {
    std::set<Tick> k, b;
    for (const auto& n : drums)
        if (isKick(n)) k.insert(n.start);
    for (const auto& n : bass) b.insert(n.start);
    if (k.empty() || b.empty()) return 0.0;
    auto near = [](const std::set<Tick>& s, Tick t) {
        auto it = s.lower_bound(t - 30);
        return it != s.end() && *it <= t + 30;
    };
    int hit = 0;
    for (Tick t : k) hit += near(b, t) ? 1 : 0;
    for (Tick t : b) hit += near(k, t) ? 1 : 0;
    return static_cast<double>(hit) / static_cast<double>(k.size() + b.size());
}

int partBass() {
    TimeMap tm(480);  // 4/4
    const Tick e = 240, bar = 1920;
    const std::vector<Note> bass{{0, 0, e, 36, 90}, {0, 3 * e, e, 38, 90}, {0, 4 * e, e, 40, 90}, {0, 7 * e + 120, 60, 41, 90}};
    std::vector<Note> drums{{0, 0, 60, 36, 110}, {0, 2 * e, 60, 36, 100}, {0, 6 * e, 60, 36, 95}, {0, e, 60, 42, 70},
                            {0, bar, 60, 36, 110}, {0, bar + 4 * e, 60, 36, 100}};
    int changed = 0;
    const auto out = kicksFollowBass(drums, bass, tm, 0, 2, &changed);
    std::set<Tick> kicks0, kicks1;
    for (const auto& n : out)
        if (isKick(n)) (n.start < bar ? kicks0 : kicks1).insert(n.start);
    CHECK((kicks0 == std::set<Tick>{0, 3 * e, 4 * e}));
    CHECK((kicks1 == std::set<Tick>{bar, bar + 4 * e}));  // no bass onsets in bar 2: unchanged
    CHECK(std::count_if(out.begin(), out.end(), [](const Note& n) { return n.pitch == 42; }) == 1);
    CHECK(changed == 4);  // removed 2e and 6e, added 3e and 4e

    auto on = composeSong(request(true));
    auto off = composeSong(request(false));
    auto off2 = composeSong(request(false));
    CHECK(on.ok() && off.ok() && off2.ok());
    const Track* d = role(on.value(), TrackRole::Drums);
    const Track* b = role(on.value(), TrackRole::Bass);
    CHECK(d && b);
    const TimeMap& tmap = on.value().timeMap;
    for (const auto& n : d->notes) {
        if (!isKick(n)) continue;
        int barIx = 0;
        while (tmap.barToTick(barIx + 1) <= n.start) ++barIx;
        const Tick a = tmap.barToTick(barIx), eighth = tmap.ticksPerBeat(barIx) / 2;
        std::set<Tick> grid;
        for (const auto& x : b->notes)
            if (x.start >= a && x.start < tmap.barToTick(barIx + 1) && (x.start - a) % eighth == 0) grid.insert(x.start);
        if (grid.empty()) continue;
        if (!(n.start == a || grid.count(n.start))) std::fprintf(stderr, "kick at %lld not on the bass\n", static_cast<long long>(n.start));
        CHECK(n.start == a || grid.count(n.start));
    }
    const double withFollow = alignment(d->notes, b->notes);
    const double without = alignment(role(off.value(), TrackRole::Drums)->notes, role(off.value(), TrackRole::Bass)->notes);
    std::fprintf(stderr, "kick-bass alignment %.3f with, %.3f without\n", withFollow, without);
    CHECK(withFollow >= 0.6 && withFollow > without);
    ComposeReport rep;
    CHECK(composeSong(request(true), &rep).ok());
    CHECK(std::any_of(rep.notes.begin(), rep.notes.end(), [](const std::string& s) { return s.find(" kicks follow the bass (") != std::string::npos; }));
    for (std::size_t i = 0; i < off.value().tracks.size(); ++i) {
        const auto& x = off.value().tracks[i].notes;
        const auto& y = off2.value().tracks[i].notes;
        CHECK(x.size() == y.size());
        for (std::size_t k = 0; k < x.size(); ++k) CHECK(x[k].start == y[k].start && x[k].pitch == y[k].pitch && x[k].velocity == y[k].velocity);
    }
    return 0;
}

int partFill() {
    auto on = composeSong(request(true));
    CHECK(on.ok());
    const Composition& c = on.value();
    const Track* d = role(c, TrackRole::Drums);
    CHECK(d);
    std::set<int> lastBars;
    for (const auto& s : c.sections) lastBars.insert(s.startBar + s.bars - 1);
    for (const auto& n : d->notes) {
        if (!isTom(n)) continue;
        int barIx = 0;
        while (c.timeMap.barToTick(barIx + 1) <= n.start) ++barIx;
        if (!lastBars.count(barIx)) std::fprintf(stderr, "tom in bar %d, inside a section\n", barIx + 1);
        CHECK(lastBars.count(barIx));
    }
    for (std::size_t i = 0; i + 1 < c.sections.size(); ++i) {
        const auto& s = c.sections[i];
        const Tick a = c.timeMap.barToTick(s.startBar), z = c.timeMap.barToTick(s.startBar + s.bars);
        const bool drumsHere = std::any_of(d->notes.begin(), d->notes.end(), [&](const Note& n) { return n.start >= a && n.start < z; });
        if (!drumsHere) continue;
        const Tick la = c.timeMap.barToTick(s.startBar + s.bars - 1);
        CHECK(std::any_of(d->notes.begin(), d->notes.end(), [&](const Note& n) { return isTom(n) && n.start >= la && n.start < z; }));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(drums_follow_bass_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if ((which.empty() || which == "bass") && partBass() != 0) return 1;
    if ((which.empty() || which == "fill") && partFill() != 0) return 1;
    std::printf("drums_follow_bass_check: OK\n");
    return 0;
}
