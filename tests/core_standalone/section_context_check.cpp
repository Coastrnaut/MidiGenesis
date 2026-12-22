// Qt-free MG-2208 (CAP-0567 AC-1) chosen context section check: links only mg_core. A 12-bar song in three sections (A
// bars 1-4 with a 4-note lead hook and chords, B bars 5-8 empty, C bars 9-12 with chords and a lead line). Regenerating
// bars 9-11 with the context arm reads only bar 8 before the region (empty: unavailable, no hook for the motif); with
// section 1 chosen the context before is the whole of section A (window = bars 1-4, available, last own note = the hook's
// last note) and the motif echoes the hook. A section after the region (section 3 for bars 5-6) is the context after.
// Refusals: no context arm, out of range, overlap (song unchanged). Without a section: the four-argument form with no
// windows equals the three-argument form, and the report names no section.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/motif_context.h"
#include "midigenesis/generators/region_context.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::edit;
constexpr Tick kBar = 1920;

ChordEvent chord(Tick start, const char* symbol, int root, std::vector<int> pcs) {
    ChordEvent ch;
    ch.start = start;
    ch.duration = kBar;
    ch.symbol = symbol;
    ch.root = root;
    ch.pitchClasses = std::move(pcs);
    return ch;
}

Note mk(Composition& c, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}

Composition song() {
    Composition c;
    c.sections = {{"A", "verse", 0, 4, 0.5, 0.5, false}, {"B", "breakdown", 4, 4, 0.3, 0.3, false}, {"C", "verse", 8, 4, 0.6, 0.5, false}};
    for (int bar : {0, 1, 2, 3, 8, 9, 10, 11}) c.chords.push_back(chord(bar * kBar, bar % 2 ? "F" : "C", bar % 2 ? 5 : 0, bar % 2 ? std::vector<int>{5, 9, 0} : std::vector<int>{0, 4, 7}));
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    t.engine = "contour_arch";
    t.notes.push_back(mk(c, 0, 480, 60));
    t.notes.push_back(mk(c, 480, 240, 64));
    t.notes.push_back(mk(c, 720, 240, 67));
    t.notes.push_back(mk(c, 960, 960, 72));
    for (int k = 0; k < 6; ++k) t.notes.push_back(mk(c, 8 * kBar + k * 960, 960, 62 + k));
    t.notes.push_back(mk(c, 11 * kBar, kBar, 60));
    c.tracks.push_back(t);
    return c;
}

RegenSpec spec(const Composition& c, int from, int to) {
    RegenSpec s;
    s.tracks = {c.tracks.front().id};
    s.startBar = from;
    s.endBar = to;
    s.seed = 7;
    s.contextAware = true;
    return s;
}

bool sameSide(const ContextSide& x, const ContextSide& y) {
    return x.available == y.available && x.reason == y.reason && x.windowBegin == y.windowBegin && x.windowEnd == y.windowEnd &&
           x.otherOnsets == y.otherOnsets && x.chord.has_value() == y.chord.has_value() &&
           x.nearestNote.has_value() == y.nearestNote.has_value() && (!x.nearestNote || x.nearestNote->id == y.nearestNote->id);
}

}  // namespace

MG_TEST_MAIN(section_context_check) {
    const Composition base = song();
    const StableId lead = base.tracks.front().id;
    const RegenScope region{{lead}, 8 * kBar, 11 * kBar};

    // One bar: bar 8 is empty, so nothing before; with section 1 the whole of section A.
    const RegionContext oneBar = buildRegionContext(base, region, lead);
    CHECK(!oneBar.before.available && oneBar.before.reason == "empty_window" && oneBar.before.windowBegin == 7 * kBar);
    CHECK(motifHook(base, oneBar).empty());
    ContextWindows w;
    w.before = std::make_pair(Tick{0}, 4 * kBar);
    const RegionContext chosen = buildRegionContext(base, region, lead, w);
    std::fprintf(stderr, "before window: one bar [%lld,%lld) available %d; section [%lld,%lld) available %d\n",
                 static_cast<long long>(oneBar.before.windowBegin), static_cast<long long>(oneBar.before.windowEnd), oneBar.before.available ? 1 : 0,
                 static_cast<long long>(chosen.before.windowBegin), static_cast<long long>(chosen.before.windowEnd), chosen.before.available ? 1 : 0);
    CHECK(chosen.before.available && chosen.before.windowBegin == 0 && chosen.before.windowEnd == 4 * kBar);
    CHECK(chosen.before.nearestNote && chosen.before.nearestNote->start == 960 && chosen.before.nearestNote->pitch == 72);
    CHECK(motifHook(base, chosen).size() == 4);
    CHECK(sameSide(chosen.after, oneBar.after));  // the other side stays one bar

    // Through regeneration: section 1 as context, with the motif option.
    {
        Composition one = base, sect = base;
        auto s = spec(base, 8, 11);
        s.motif = true;
        auto r1 = regenerateRegion(one, s);
        CHECK(r1.ok() && r1.value().contextSection == 0 && r1.value().motifPlaced == 0 && !r1.value().motifUnavailable.empty());
        s.contextSection = 1;
        auto r2 = regenerateRegion(sect, s);
        CHECK(r2.ok());
        std::fprintf(stderr, "motif placed: one bar %d (%s), section 1 %d\n", r1.value().motifPlaced, r1.value().motifUnavailable.c_str(), r2.value().motifPlaced);
        CHECK(r2.value().contextSection == 1 && r2.value().contextWindowBegin == 0 && r2.value().contextWindowEnd == 4 * kBar);
        CHECK(r2.value().motifPlaced > 0 && r2.value().motifUnavailable.empty());
        CHECK(one.tracks != sect.tracks);
    }

    // A section after the region: section 3 for bars 5-6 is the context after.
    {
        const RegenScope early{{lead}, 4 * kBar, 6 * kBar};
        ContextWindows after;
        after.after = std::make_pair(8 * kBar, 12 * kBar);
        const RegionContext ctx = buildRegionContext(base, early, lead, after);
        CHECK(ctx.after.available && ctx.after.windowBegin == 8 * kBar && ctx.after.windowEnd == 12 * kBar);
        CHECK(ctx.after.nearestNote && ctx.after.nearestNote->start == 8 * kBar);
        CHECK(!buildRegionContext(base, early, lead).after.available);  // bar 7 alone is empty
        Composition c = base;
        auto s = spec(base, 4, 6);
        s.contextSection = 3;
        auto r = regenerateRegion(c, s);
        CHECK(r.ok() && r.value().contextSection == 3 && r.value().contextWindowBegin == 8 * kBar && r.value().contextApplied);
    }

    // Refusals leave the song unchanged.
    {
        Composition c = base;
        auto s = spec(base, 8, 11);
        s.contextAware = false;
        s.contextSection = 1;
        auto r = regenerateRegion(c, s);
        CHECK(!r.ok() && r.error().code == "regen.context_required" && c.tracks == base.tracks);
        for (int bad : {0, 4, -1}) {
            auto t = spec(base, 8, 11);
            t.contextSection = bad;
            auto q = regenerateRegion(c, t);
            CHECK(!q.ok() && q.error().code == "regen.context_section" && c.tracks == base.tracks);
        }
        auto o = spec(base, 8, 11);
        o.contextSection = 3;
        auto q = regenerateRegion(c, o);
        CHECK(!q.ok() && q.error().code == "regen.context_section" && c.tracks == base.tracks);
        std::fprintf(stderr, "overlap: %s\n", q.error().message.c_str());
        CHECK(q.error().message.find("context section 3 (C, bars 9-12)") != std::string::npos);
    }

    // No windows: the four-argument form equals the three-argument form.
    const RegionContext none = buildRegionContext(base, region, lead, ContextWindows{});
    CHECK(sameSide(none.before, oneBar.before) && sameSide(none.after, oneBar.after) && none.finalBeatBegin == oneBar.finalBeatBegin);
    std::printf("section_context_check: OK\n");
    return 0;
}
