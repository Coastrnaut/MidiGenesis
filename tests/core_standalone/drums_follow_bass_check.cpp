// MG-2073: drums follow the bass (opt-in ComposeRequest::drumsFollowBass, kicksFollowBass).
// Parts (argument), one per ledger test:
//   bass (backlog.cap_0477c.ac01_drums_conditioned_on_bass_chords, AC-5):
//     1. planted bar: bass on eighths 0, 3, 4 and a sixteenth off the grid; kicks on 0, 2, 6 -> kicks exactly on
//        0, 3, 4 (the off-grid bass onset gets none); hats untouched; a bar without bass onsets is unchanged;
//     2. a song (pop, humanize off) with drumsFollowBass: every kick in a bar with eighth-grid bass onsets is on such
//        an onset or the downbeat; kick-bass alignment (groove.kick_bass_alignment's raw, tolerance 30 ticks) is at
//        least 0.6 and higher than the same song without it; a note per changed section is reported;
//     3. without the switch two requests give equal notes (the existing route is untouched).
//     4. drumsFollowParts on a planted part: a bar in which the bass rests gets kicks on its chord changes, a bar without
//        drums stays silent; the cross-track sync check (rhythm.cross_track_beat_sync) refuses the kicks written without
//        reading the bass and passes after; a song passes it and is not below the song without the switch;
//     5. the switch is stored only when on and comes back.
//   fill (backlog.cap_0477c.ac02_drum_fill_at_section_edges, AC-6):
//     6. in that song every tom (41, 43, 45, 47, 48, 50) lies in the last bar of a section, and every section that
//        has drums and is followed by another section has toms in its last bar; a fill moved into the section is refused;
//     7. a planted fill is fitted to the part above it, hit by hit; the fills of a drumsFollowParts song meet the parts.
// Usage: drums_follow_bass_check [part].
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/export/package.h"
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

ComposeRequest partsRequest() {
    ComposeRequest r = request(false);
    r.drumsFollowParts = true;
    return r;
}

// The cross-track sync check on two parts, the kicks and the bass; -1 when the metric cannot tell.
double beatSync(const TimeMap& tm, const std::vector<Note>& drums, const std::vector<Note>& bass) {
    Composition c;
    c.timeMap = tm;
    Track kicks, low;
    kicks.name = "Kicks";
    kicks.role = TrackRole::Drums;
    kicks.channel = 9;
    for (const auto& n : drums)
        if (isKick(n)) kicks.notes.push_back(n);
    low.name = "Bass";
    low.role = TrackRole::Bass;
    low.notes = bass;
    c.tracks = {kicks, low};
    for (const auto& m : analysis::computeSymbolicMetrics(c))
        if (m.id == "rhythm.cross_track_beat_sync" && !m.unknown) return m.raw;
    return -1.0;
}
constexpr double kSyncLow = 0.3;  // the start of the metric's documented range

int partParts() {
    CHECK(analysis::findMetricSpec("rhythm.cross_track_beat_sync")->targetLow == kSyncLow);
    const TimeMap tm(480);  // 4/4
    const Tick beat = 480, bar = 1920;
    // Bars 1 to 4: bass on beats 1 and 2, kicks written without reading it on beats 3 and 4. Bar 5: no bass, two chords.
    // Bar 6: bass, but no drums.
    std::vector<Note> bass, drums;
    for (Tick b : {0, 1, 2, 3, 5})
        for (Tick x : {0, 1}) bass.push_back({0, b * bar + x * beat, beat, 36, 90});
    for (Tick b : {0, 1, 2, 3})
        for (Tick x : {2, 3}) drums.push_back({0, b * bar + x * beat, 60, 36, 100});
    drums.push_back({0, 4 * bar + 3 * beat, 60, 36, 90});
    std::vector<ChordEvent> chords(2);
    chords[0].start = 4 * bar;
    chords[1].start = 4 * bar + 2 * beat;
    chords[0].duration = chords[1].duration = 2 * beat;
    const double before = beatSync(tm, drums, bass);
    CHECK(before >= 0.0 && before < kSyncLow);  // planted failure: the drums do not read the bass
    DrumFollowCounts done;
    const auto out = drumsFollowParts(drums, bass, bass, chords, tm, 0, 6, false, &done);
    CHECK(beatSync(tm, out, bass) >= kSyncLow);
    std::set<Tick> kicks;
    for (const auto& n : out) kicks.insert(n.start);
    std::set<Tick> want;
    for (Tick b : {0, 1, 2, 3})
        for (Tick x : {0, 1}) want.insert(b * bar + x * beat);
    want.insert({4 * bar, 4 * bar + 2 * beat, 4 * bar + 3 * beat});
    CHECK(kicks == want);
    CHECK(done.kicks == 18);  // four bars: two removed and two added each; two chord changes

    const auto on = composeSong(partsRequest());
    const auto off = composeSong(request(false));
    CHECK(on.ok() && off.ok());
    const Track *d = role(on.value(), TrackRole::Drums), *b = role(on.value(), TrackRole::Bass);
    const Track *d0 = role(off.value(), TrackRole::Drums), *b0 = role(off.value(), TrackRole::Bass);
    CHECK(d && b && d0 && b0);
    const double with = beatSync(on.value().timeMap, d->notes, b->notes), without = beatSync(off.value().timeMap, d0->notes, b0->notes);
    std::printf("kick-bass beat sync %.3f with drumsFollowParts, %.3f without\n", with, without);
    CHECK(with >= kSyncLow && with >= without);

    CHECK(!exporter::requestToJson(request(false)).contains("drumsFollowParts"));
    CHECK(exporter::requestFromJson(exporter::requestToJson(partsRequest())).drumsFollowParts);
    return 0;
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

// The first fault of the fill places, empty when every fill is at a section edge and none is missing.
std::string fillFault(const Composition& c) {
    const Track* d = role(c, TrackRole::Drums);
    if (!d) return "no drums";
    std::set<int> lastBars;
    for (const auto& s : c.sections) lastBars.insert(s.startBar + s.bars - 1);
    for (const auto& n : d->notes) {
        const int bar = c.timeMap.tickToBar(n.start).bar;
        if (isTom(n) && !lastBars.count(bar)) return "a tom in bar " + std::to_string(bar + 1) + ", inside a section";
    }
    for (std::size_t i = 0; i + 1 < c.sections.size(); ++i) {
        const auto& s = c.sections[i];
        const Tick a = c.timeMap.barToTick(s.startBar), last = c.timeMap.barToTick(s.startBar + s.bars - 1), z = c.timeMap.barToTick(s.startBar + s.bars);
        const bool drumsHere = std::any_of(d->notes.begin(), d->notes.end(), [&](const Note& n) { return n.start >= a && n.start < z; });
        const bool fill = std::any_of(d->notes.begin(), d->notes.end(), [&](const Note& n) { return isTom(n) && n.start >= last && n.start < z; });
        if (drumsHere && !fill) return "no fill at the end of section " + s.label;
    }
    return "";
}

// Part onsets on the sixteenth-note grid under the closing fills, and how many of them have a fill hit within 30 ticks.
struct FillFit {
    int onsets = 0, met = 0;
};
FillFit fillFit(const Composition& c) {
    FillFit out;
    const Track* d = role(c, TrackRole::Drums);
    for (std::size_t i = 0; d && i + 1 < c.sections.size(); ++i) {
        const int bar = c.sections[i].startBar + c.sections[i].bars - 1;
        const Tick a = c.timeMap.barToTick(bar), z = c.timeMap.barToTick(bar + 1), sixteenth = c.timeMap.ticksPerBeat(bar) / 4;
        Tick from = z;
        for (const auto& n : d->notes)
            if (isTom(n) && n.start >= a && n.start < z) from = std::min(from, n.start);
        std::set<Tick> onsets;
        for (const auto& t : c.tracks)
            if (t.role != TrackRole::Drums && t.role != TrackRole::Percussion)
                for (const auto& n : t.notes)
                    if (n.start >= from && n.start < z && (n.start - a) % sixteenth == 0) onsets.insert(n.start);
        for (Tick t : onsets) {
            ++out.onsets;
            out.met += std::any_of(d->notes.begin(), d->notes.end(), [&](const Note& n) { return (isTom(n) || n.pitch == 38 || n.pitch == 40) && std::llabs(n.start - t) <= 30; }) ? 1 : 0;
        }
    }
    return out;
}

int partFill() {
    ComposeReport report;
    const auto bassOnly = composeSong(request(true)), parts = composeSong(partsRequest(), &report);
    CHECK(bassOnly.ok() && parts.ok());
    for (const auto* c : {&bassOnly.value(), &parts.value()}) {
        const auto fault = fillFault(*c);
        if (!fault.empty()) std::fprintf(stderr, "%s\n", fault.c_str());
        CHECK(fault.empty());
    }
    Composition moved = parts.value();  // planted failure: the first fill one bar early, in the middle of the section
    const auto& first = moved.sections.front();
    const Tick from = moved.timeMap.barToTick(first.startBar + first.bars - 1), bar = moved.timeMap.ticksPerBar(0);
    for (auto& t : moved.tracks)
        if (t.role == TrackRole::Drums)
            for (auto& n : t.notes)
                if (isTom(n) && n.start >= from && n.start < from + bar) n.start -= bar;
    CHECK(!fillFault(moved).empty());

    // A planted fill of sixteenths from beat 3 on, without its fourth hit. The part above plays with hits 1, 4 and 6.
    const TimeMap tm(480);
    const Tick x = 120, start = 960;
    std::vector<Note> drums{{0, 0, 60, 36, 100}, {0, 480, 60, 38, 100}};
    const int pitches[] = {50, 50, 47, 47, 45, 45, 38, 38};
    for (int i = 0; i < 8; ++i)
        if (i != 3) drums.push_back({0, start + i * x, 60, pitches[i], 80 + 4 * i});
    const std::vector<Note> part{{0, start, x, 60, 90}, {0, start + 3 * x, x, 62, 90}, {0, start + 5 * x, x, 64, 90}};
    DrumFollowCounts done;
    const auto fitted = drumsFollowParts(drums, {}, part, {}, tm, 0, 1, true, &done);
    std::vector<std::pair<Tick, int>> hits;  // (sixteenth of the fill, velocity)
    for (const auto& n : fitted)
        if (n.start >= start) hits.emplace_back((n.start - start) / x, n.velocity);
    CHECK((hits == std::vector<std::pair<Tick, int>>{{0, 88}, {2, 88}, {3, 96}, {4, 96}, {5, 108}, {6, 104}}));
    CHECK(done.fillOnsets == 3 && done.metBefore == 2 && done.fillHits == 3);
    const auto open = drumsFollowParts(drums, {}, part, {}, tm, 0, 1, false);  // no section change: the fill stays
    CHECK(open == drums);

    const auto fit = fillFit(parts.value()), plain = fillFit(composeSong(request(false)).value());
    std::printf("part onsets met by the fills: %d of %d with drumsFollowParts, %d of %d without\n", fit.met, fit.onsets, plain.met, plain.onsets);
    CHECK(fit.onsets > 0 && fit.met == fit.onsets);
    CHECK(std::any_of(report.notes.begin(), report.notes.end(), [](const std::string& s) { return s.find(" fill fits the parts (") != std::string::npos; }));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(drums_follow_bass_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if ((which.empty() || which == "bass") && (partBass() != 0 || partParts() != 0)) return 1;
    if ((which.empty() || which == "fill") && partFill() != 0) return 1;
    std::printf("drums_follow_bass_check: OK\n");
    return 0;
}
