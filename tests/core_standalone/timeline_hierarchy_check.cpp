// Qt-free timeline hierarchy check (MG-432): links only mg_core and runs in every preset incl. core-only.
// Sections, regions and clips equal a per-tick brute-force oracle on fixed and randomized songs (variable meters,
// gaps, overlaps); every valid note is in exactly one clip; the song is byte-identical after build and queries; a
// model built before an edit is stale afterwards; plan status none/matched/detached/unloadable; typed refusals; the
// type is read-only (compile-time checks); a 160-bar 100,000-note song builds (time printed, not a threshold).
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/timeline/hierarchy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::tl;

// Read-only shape (no duplicated editable authority): construction only via build(), queries return const views.
static_assert(!std::is_default_constructible_v<Timeline>);
static_assert(std::is_same_v<decltype(std::declval<const Timeline&>().sections()), const std::vector<SectionEntry>&>);
static_assert(std::is_same_v<decltype(std::declval<const Timeline&>().regions()), const std::vector<Region>&>);
static_assert(std::is_same_v<decltype(std::declval<const Timeline&>().lanes()), const std::vector<TrackLane>&>);
static_assert(std::is_same_v<decltype(std::declval<const Timeline&>().timeMap()), const TimeMap&>);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

bool validNote(const Note& n) {
    return n.duration > 0 && n.pitch >= 0 && n.pitch <= 127 && n.start >= 0 && n.end() <= roll::kMaxTick;
}

// Independent bar rounding: walk bars accumulating ticksPerBar.
Tick barRound(const TimeMap& tm, Tick t, int* barOut) {
    Tick acc = 0;
    int b = 0;
    while (acc < t) { acc += tm.ticksPerBar(b); ++b; }
    if (barOut) *barOut = b;
    return acc;
}

struct OracleClip { std::size_t notes = 0, locked = 0; Tick first = 0, last = 0; };

// Per-tick oracle: owner[t] = earliest-starting (then lowest index) section containing t, or -1.
int compareOracle(const Composition& c, const Timeline& tl) {
    const TimeMap& tm = c.timeMap;
    std::vector<std::pair<Tick, Tick>> sec;
    for (const auto& s : c.sections) sec.push_back({tm.barToTick(s.startBar), tm.barToTick(s.startBar + s.bars)});
    Tick end = 0;
    for (const auto& [b, e] : sec) end = std::max(end, e);
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (validNote(n)) end = std::max(end, n.end());
    int endBar = 0;
    end = barRound(tm, end, &endBar);
    CHECK(tl.endTick() == end);
    CHECK(tl.endBar() == endBar);
    CHECK(tl.timeMap().ppq() == tm.ppq());
    // sections
    CHECK(tl.sections().size() == c.sections.size());
    bool anyOverlap = false;
    for (std::size_t i = 0; i < sec.size(); ++i) {
        const auto& e = tl.sections()[i];
        CHECK(e.index == i);
        CHECK(e.begin == sec[i].first && e.end == sec[i].second);
        CHECK(e.label == c.sections[i].label && e.type == c.sections[i].type);
        CHECK(e.startBar == c.sections[i].startBar && e.bars == c.sections[i].bars && e.locked == c.sections[i].locked);
        CHECK(e.key == "sec1/" + std::to_string(i) + "/" + std::to_string(c.sections[i].startBar) + "/" + c.sections[i].label);
        bool ov = false;
        for (std::size_t j = 0; j < sec.size(); ++j)
            if (j != i && sec[j].first < sec[i].second && sec[i].first < sec[j].second) ov = true;
        CHECK(e.overlaps == ov);
        anyOverlap = anyOverlap || ov;
    }
    CHECK(tl.hasOverlaps() == anyOverlap);
    // regions as maximal runs of equal owner
    std::vector<int> owner(static_cast<std::size_t>(end), -1);
    for (Tick t = 0; t < end; ++t) {
        int best = -1;
        for (std::size_t i = 0; i < sec.size(); ++i) {
            if (t < sec[i].first || t >= sec[i].second) continue;
            if (best < 0 || sec[i].first < sec[std::size_t(best)].first) best = int(i);
        }
        owner[std::size_t(t)] = best;
    }
    std::vector<Region> runs;
    for (Tick t = 0; t < end;) {
        Tick u = t;
        while (u < end && owner[std::size_t(u)] == owner[std::size_t(t)]) ++u;
        Region r;
        r.kind = owner[std::size_t(t)] < 0 ? RegionKind::Gap : RegionKind::Section;
        r.section = owner[std::size_t(t)] < 0 ? kNoSection : std::size_t(owner[std::size_t(t)]);
        r.begin = t;
        r.end = u;
        r.firstBar = tm.tickToBar(t).bar;
        r.endBar = tm.tickToBar(u - 1).bar + 1;
        runs.push_back(r);
        t = u;
    }
    CHECK(tl.regions() == runs);
    for (Tick t = 0; t < end; t += std::max<Tick>(1, end / 97)) {
        std::size_t r = tl.regionAt(t);
        CHECK(r < runs.size() && runs[r].begin <= t && t < runs[r].end);
    }
    CHECK(tl.regionAt(end) == kNoRegion);
    CHECK(tl.regionAt(-1) == kNoRegion);
    // lanes and clips
    CHECK(tl.lanes().size() == c.tracks.size());
    std::size_t total = 0, rejected = 0;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        const TrackLane& lane = tl.lanes()[ti];
        CHECK(lane.trackId == t.id && lane.name == t.name && lane.role == t.role);
        CHECK(lane.muted == t.muted && lane.solo == t.solo && lane.locked == t.locked);
        CHECK(tl.lane(t.id) == &lane);
        std::map<std::size_t, OracleClip> clips;
        std::size_t valid = 0;
        for (const auto& n : t.notes) {
            if (!validNote(n)) { ++rejected; continue; }
            ++valid;
            std::size_t r = 0;
            while (!(runs[r].begin <= n.start && n.start < runs[r].end)) ++r;
            auto& oc = clips[r];
            if (oc.notes == 0) { oc.first = n.start; oc.last = n.end(); }
            ++oc.notes;
            oc.locked += (n.locked || t.locked) ? 1 : 0;
            oc.first = std::min(oc.first, n.start);
            oc.last = std::max(oc.last, n.end());
        }
        total += valid;
        CHECK(lane.noteCount == valid);
        CHECK(lane.clips.size() == clips.size());
        std::size_t k = 0, inClips = 0;
        for (const auto& [r, oc] : clips) {
            const Clip& cl = lane.clips[k++];
            CHECK(cl.trackId == t.id && cl.region == r);
            CHECK(cl.begin == runs[r].begin && cl.end == runs[r].end);
            CHECK(cl.noteCount == oc.notes && cl.lockedNotes == oc.locked);
            CHECK(cl.firstStart == oc.first && cl.lastEnd == oc.last);
            inClips += cl.noteCount;
        }
        CHECK(inClips == valid);  // every valid note in exactly one clip
    }
    CHECK(tl.noteCount() == total);
    CHECK(tl.rejected() == rejected);
    return 0;
}

Composition fixture() {
    Composition c;
    c.title = "Timeline fixture";
    c.timeMap = TimeMap(480);
    c.timeMap.setMeter(4, 3, 4);  // bars 0-3 in 4/4 (1920), from bar 4 in 3/4 (1440)
    c.timeMap.setMeter(9, 7, 8);  // from bar 9 in 7/8 (1680)
    c.sections = {
        Section{"intro", "intro", 0, 4, 0.3, 0.2, false},
        Section{"build", "build", 4, 4, 0.6, 0.5, true},
        Section{"theme", "theme", 10, 2, 0.8, 0.6, false},
    };
    StableId id = 1;
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = 100 + t;
        tr.name = "T" + std::to_string(t);
        tr.role = t == 0 ? TrackRole::Bass : TrackRole::Lead;
        for (Tick s : {Tick(0), Tick(1900), Tick(7680), Tick(13440), Tick(14000), Tick(17000), Tick(20000)}) {
            if (t == 2 && s > 7680) continue;
            Note n;
            n.id = id++;
            n.start = s + t;
            n.duration = 240;
            n.pitch = 50 + t;
            n.locked = (s == 1900 && t == 1);
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    c.tracks[1].muted = true;
    c.tracks[2].locked = true;
    c.tracks[0].solo = true;
    c.nextId = id;
    return c;
}

Composition randomSong(std::uint64_t seed) {
    Lcg r{seed * 2654435761ULL + 7};
    Composition c;
    c.timeMap = TimeMap(12);
    int m = int(r.range(0, 3));
    for (int i = 0; i < m; ++i) {
        const int dens[] = {2, 4, 8};
        c.timeMap.setMeter(int(r.range(1, 20)), int(r.range(1, 9)), dens[r.range(0, 2)]);
    }
    int ns = int(r.range(0, 6));
    for (int i = 0; i < ns; ++i)
        c.sections.push_back(Section{"s" + std::to_string(i), i % 2 ? "build" : "theme", int(r.range(0, 24)), int(r.range(1, 8)), 0.5, 0.5, r.range(0, 4) == 0});
    if (r.range(0, 1)) std::sort(c.sections.begin(), c.sections.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    int nt = int(r.range(0, 4));
    StableId id = 1;
    for (int t = 0; t < nt; ++t) {
        Track tr;
        tr.id = 1000 + StableId(t) * 7;
        tr.name = "r" + std::to_string(t);
        tr.locked = r.range(0, 5) == 0;
        tr.muted = r.range(0, 3) == 0;
        int nn = int(r.range(0, 40));
        for (int i = 0; i < nn; ++i) {
            Note n;
            n.id = id++;
            n.start = r.range(-5, 1200);
            n.duration = r.range(-2, 60);
            n.pitch = int(r.range(-1, 128));
            n.locked = r.range(0, 6) == 0;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    c.nextId = id;
    return c;
}

int checkBuild(const Composition& c) {
    const std::string before = toJson(c).dump();
    auto tl = Timeline::build(c);
    CHECK(tl.ok());
    CHECK(compareOracle(c, tl.value()) == 0);
    CHECK(toJson(c).dump() == before);  // build and queries never mutate the song
    CHECK(tl->isCurrentFor(c));
    CHECK(tl->fingerprint() == songFingerprint(c));
    return 0;
}

int fixedFixture() {
    Composition c = fixture();
    CHECK(checkBuild(c) == 0);
    auto tl = Timeline::build(c).take();
    // hand-computed: bar ticks 0,1920,...,7680 (bar 4), +1440 each to bar 9 = 14880, then 1680 per bar
    CHECK(tl.sections()[0].begin == 0 && tl.sections()[0].end == 7680);
    CHECK(tl.sections()[1].begin == 7680 && tl.sections()[1].end == 13440);
    CHECK(tl.sections()[2].begin == 14880 + 1680 && tl.sections()[2].end == 14880 + 3 * 1680);
    CHECK(tl.regions().size() == 5);  // intro, build, gap bars 8-9, theme, tail gap
    CHECK(tl.regions()[2].kind == RegionKind::Gap && tl.regions()[2].begin == 13440 && tl.regions()[2].end == 16560);
    CHECK(tl.regions()[2].firstBar == 8 && tl.regions()[2].endBar == 10);
    CHECK(tl.regions()[4].kind == RegionKind::Gap && tl.regions()[4].end == tl.endTick());
    CHECK(tl.endTick() == 14880 + 4 * 1680);  // note at 20000+240 rounds up to bar 13 end
    CHECK(tl.lanes()[0].clips.size() == 5);
    CHECK(tl.lanes()[2].clips.size() == 2);
    CHECK(tl.lanes()[1].clips[0].lockedNotes == 1);
    CHECK(tl.lanes()[2].clips[0].lockedNotes == 2);  // track lock counts every note
    CHECK(tl.planStatus() == PlanStatus::None);
    CHECK(tl.sections()[1].source == SectionSource::Score);
    CHECK(planStatusName(PlanStatus::Detached) == "detached" && sectionSourceName(SectionSource::Plan) == "plan");
    // overlap: theme moved into build -> earlier-starting build owns the overlap
    Composition o = c;
    o.sections[2].startBar = 6;
    CHECK(checkBuild(o) == 0);
    auto ot = Timeline::build(o).take();
    CHECK(ot.hasOverlaps() && ot.sections()[1].overlaps && ot.sections()[2].overlaps && !ot.sections()[0].overlaps);
    // empty song and song without sections
    Composition e;
    CHECK(checkBuild(e) == 0);
    auto et = Timeline::build(e).take();
    CHECK(et.endTick() == 0 && et.regions().empty() && et.lanes().empty());
    Composition ns = c;
    ns.sections.clear();
    CHECK(checkBuild(ns) == 0);
    auto nt = Timeline::build(ns).take();
    CHECK(nt.regions().size() == 1 && nt.lanes()[0].clips.size() == 1);
    Track empty;
    empty.id = 999;
    ns.tracks.push_back(empty);
    CHECK(checkBuild(ns) == 0);
    CHECK(Timeline::build(ns)->lane(999)->clips.empty());
    CHECK(Timeline::build(ns)->lane(12345) == nullptr);
    return 0;
}

int staleness() {
    Composition c = fixture();
    auto tl = Timeline::build(c).take();
    std::vector<Composition> edits;
    edits.push_back(c); edits.back().tracks[0].notes[0].pitch += 1;
    edits.push_back(c); edits.back().sections[1].startBar = 5;
    edits.push_back(c); edits.back().tracks[1].muted = false;
    edits.push_back(c); edits.back().metadata["mgl.plan"] = "MGL 1\n";
    edits.push_back(c); edits.back().tracks[2].notes.pop_back();
    for (const auto& e : edits) {
        CHECK(!tl.isCurrentFor(e));
        CHECK(checkBuild(e) == 0);
    }
    CHECK(tl.isCurrentFor(c));
    return 0;
}

int planStatuses() {
    const char* text = "MGL 1\nCOMPOSITION \"Minimal form\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\n"
                       "SECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\n"
                       "HARMONY main { Am | F | C | G }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n"
                       "TRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
    auto lr = orch::wb::loadPlan(text, 7);
    CHECK(lr.ok());
    const Composition& c = *lr.composition;
    CHECK(c.sections.size() == 2);
    CHECK(checkBuild(c) == 0);
    auto tl = Timeline::build(c).take();
    CHECK(tl.planStatus() == PlanStatus::Matched);
    CHECK(tl.sections()[0].source == SectionSource::Plan && tl.sections()[1].source == SectionSource::Plan);
    // manual edit: score section renamed and resized -> detached; score stays authoritative
    Composition d = c;
    d.sections[1].label = "B2";
    d.sections[1].bars = 4;
    auto dt = Timeline::build(d).take();
    CHECK(dt.planStatus() == PlanStatus::Detached);
    CHECK(dt.sections()[0].source == SectionSource::Plan && dt.sections()[1].source == SectionSource::Score);
    CHECK(dt.sections()[1].end == d.timeMap.barToTick(d.sections[1].startBar + 4));
    Composition extra = c;
    extra.sections.push_back(Section{"C", "outro", 16, 2, 0.5, 0.5, false});
    CHECK(Timeline::build(extra)->planStatus() == PlanStatus::Detached);
    Composition bad = c;
    bad.metadata["mgl.plan"] = "this is not MGL {";
    auto bt = Timeline::build(bad);
    CHECK(bt.ok() && bt->planStatus() == PlanStatus::Unloadable);
    CHECK(bt->sections()[0].source == SectionSource::Score);
    CHECK(compareOracle(bad, bt.value()) == 0);
    return 0;
}

int refusals() {
    Composition c = fixture();
    Composition dup = c;
    dup.tracks[1].id = dup.tracks[0].id;
    auto r = Timeline::build(dup);
    CHECK(!r.ok() && r.error().code == "timeline.duplicate_track_id");
    for (auto [start, bars] : {std::pair{0, 0}, std::pair{2, -1}, std::pair{-1, 4}}) {
        Composition s = c;
        s.sections[1].startBar = start;
        s.sections[1].bars = bars;
        auto sr = Timeline::build(s);
        CHECK(!sr.ok() && sr.error().code == "timeline.section_range");
    }
    Composition huge = c;
    huge.sections[0].bars = 2'000'000'000;
    auto hr = Timeline::build(huge);
    CHECK(!hr.ok() && hr.error().code == "timeline.section_range");
    auto tm = Timeline::build(c, 5);
    CHECK(!tm.ok() && tm.error().code == "timeline.too_many_notes");
    // invalid notes are skipped and counted, never refused
    Composition inv = c;
    Note n;
    n.id = 9999;
    n.start = -10;
    n.duration = 10;
    inv.tracks[0].notes.push_back(n);
    n.start = 10; n.duration = 0; inv.tracks[0].notes.push_back(n);
    n.duration = 10; n.pitch = 200; inv.tracks[0].notes.push_back(n);
    n.pitch = 60; n.start = roll::kMaxTick; inv.tracks[0].notes.push_back(n);
    auto ir = Timeline::build(inv);
    CHECK(ir.ok() && ir->rejected() == 4);
    CHECK(compareOracle(inv, ir.value()) == 0);
    return 0;
}

int randomized() {
    for (std::uint64_t seed = 1; seed <= 300; ++seed) {
        Composition c = randomSong(seed);
        if (checkBuild(c) != 0) { std::fprintf(stderr, "seed %llu\n", static_cast<unsigned long long>(seed)); return 1; }
    }
    return 0;
}

int large() {
    Composition c;
    c.timeMap = TimeMap(480);
    c.timeMap.setMeter(64, 3, 4);
    c.timeMap.setMeter(96, 4, 4);
    const char* kinds[] = {"intro", "build", "theme", "break", "climax", "outro"};
    for (int i = 0; i < 20; ++i) c.sections.push_back(Section{"s" + std::to_string(i), kinds[i % 6], i * 8, 8, 0.5, 0.5, false});
    const Tick end = c.timeMap.barToTick(160);
    Lcg r{42};
    StableId id = 1;
    for (int t = 0; t < 10; ++t) {
        Track tr;
        tr.id = 50 + StableId(t);
        tr.name = "L" + std::to_string(t);
        for (int i = 0; i < 10'000; ++i) {
            Note n;
            n.id = id++;
            n.start = r.range(0, end - 481);
            n.duration = r.range(30, 480);
            n.pitch = int(r.range(24, 100));
            tr.notes.push_back(n);
        }
        tr.sortEvents();
        c.tracks.push_back(tr);
    }
    c.nextId = id;
    const std::string before = toJson(c).dump();
    auto t0 = std::chrono::steady_clock::now();
    auto tl = Timeline::build(c);
    auto t1 = std::chrono::steady_clock::now();
    CHECK(tl.ok());
    CHECK(tl->noteCount() == 100'000);
    CHECK(tl->endBar() == 160 && tl->regions().size() == 20);
    std::size_t clips = 0;
    for (const auto& l : tl->lanes()) clips += l.clips.size();
    CHECK(clips == 200);
    CHECK(toJson(c).dump() == before);
    std::printf("large fixture: 160 bars, 100000 notes, build %.1f ms (includes fingerprint)\n",
                std::chrono::duration<double, std::milli>(t1 - t0).count());
    return 0;
}

}  // namespace

MG_TEST_MAIN(timeline_hierarchy_check) {
    if (fixedFixture()) return 1;
    if (staleness()) return 1;
    if (planStatuses()) return 1;
    if (refusals()) return 1;
    if (randomized()) return 1;
    if (large()) return 1;
    std::printf("timeline_hierarchy_check: OK\n");
    return 0;
}
