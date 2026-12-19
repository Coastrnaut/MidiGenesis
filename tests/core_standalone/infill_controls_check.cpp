// MG-1496: infill honours per-bar density, polyphony, pitch range and busyness. A toy engine writes a three-note chord
// (pitches 41, 66, 95) on every sixteenth of every bar, so without controls the infill is out of range, dense, busy and
// polyphonic. Bars 3-6 (0-based 2..6) of a lead part and a drum part are regenerated with each control in turn.
// Test: backlog.cap_0162.ac02_infill_honours_controls
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/math.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::edit;
using gen::GeneratorRegistry;
using gen::StrategyInfo;
using gen::StrategyInput;

namespace {

constexpr int kStart = 2, kEnd = 6;

GeneratorRegistry toyRegistry() {
    GeneratorRegistry r;
    StrategyInfo s;
    s.id = "toy_busy";
    s.name = "toy_busy";
    s.category = "melody";
    s.roles = {TrackRole::Lead, TrackRole::Drums};
    s.description = "Test engine: a chord on every sixteenth.";
    s.provenance = "test fixture";
    r.add(s, [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        std::vector<Note> v;
        const Tick six = in.ctx.timeMap.ppq() / 4;
        for (int bar = in.startBar; bar < in.startBar + in.bars; ++bar)
            for (int k = 0; k < 16; ++k)
                for (int p : {41, 66, 95}) v.push_back({0, in.ctx.timeMap.barToTick(bar) + k * six, six, p, 90});
        return v;
    });
    return r;
}

Composition song() {
    Composition c;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    lead.program = 0;
    Track drums;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    for (int bar = 0; bar < 8; ++bar)
        for (int q = 0; q < 4; ++q) {
            Note n{c.allocateId(), c.timeMap.barToTick(bar) + q * 480, 240, 60, 90};
            if (bar == 3 && q == 0) { n.locked = true; n.duration = 960; }  // a kept note sounding over two beats
            lead.notes.push_back(n);
            drums.notes.push_back({c.allocateId(), c.timeMap.barToTick(bar) + q * 480, 120, 36, 100});
        }
    c.tracks = {lead, drums};
    return c;
}

RegenSpec spec(const Composition& c, std::size_t track, std::optional<InfillControls> k) {
    RegenSpec s;
    s.tracks = {c.tracks[track].id};
    s.startBar = kStart;
    s.endBar = kEnd;
    s.strategy = "toy_busy";
    s.controls = std::move(k);
    return s;
}

// New notes of the track: in the region and not locked.
std::vector<Note> fresh(const Composition& c, std::size_t track) {
    std::vector<Note> out;
    const Tick a = c.timeMap.barToTick(kStart), b = c.timeMap.barToTick(kEnd);
    for (const auto& n : c.tracks[track].notes)
        if (n.start >= a && n.start < b && !n.locked) out.push_back(n);
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(infill_controls_check, int, char**) {
    const GeneratorRegistry toy = toyRegistry();
    const Composition base = song();

    // Without controls the toy infill is out of range, dense and busy (the controls below are exercised).
    Composition plain = base;
    auto r0 = regenerateRegion(plain, spec(plain, 0, std::nullopt), toy);
    CHECK(r0);
    int outside = 0;
    for (const auto& n : fresh(plain, 0))
        if (n.pitch < 60 || n.pitch > 71) ++outside;
    CHECK(outside > 0);
    CHECK(fresh(plain, 0).size() > 4 * 16);

    // US3: empty controls change nothing (same event hash, zero counters).
    Composition empty = base;
    auto re = regenerateRegion(empty, spec(empty, 0, InfillControls{}), toy);
    CHECK(re);
    CHECK(re.value().eventHash == r0.value().eventHash);
    CHECK(empty.tracks == plain.tracks);
    CHECK(re.value().controlsFolded + re.value().controlsLeftOutRange + re.value().controlsLeftOutBusyness +
              re.value().controlsLeftOutDensity + re.value().controlsLeftOutPolyphony == 0);

    // US1: range 60..71 folds by octaves; every new note inside.
    {
        Composition c = base;
        InfillControls k;
        k.low = 60;
        k.high = 71;
        auto r = regenerateRegion(c, spec(c, 0, k), toy);
        CHECK(r);
        CHECK(!fresh(c, 0).empty());
        std::set<int> pitches;
        for (const auto& n : fresh(c, 0)) {
            CHECK(n.pitch >= 60 && n.pitch <= 71);
            pitches.insert(n.pitch);
        }
        CHECK(pitches == (std::set<int>{65, 66, 71}));  // 41 + 24, 66, 95 - 24
        CHECK(r.value().controlsFolded > 0);
        CHECK(r.value().controlsLeftOutRange == 0);
    }
    // A range narrower than an octave leaves out what no octave move fits.
    {
        Composition c = base;
        InfillControls k;
        k.low = 64;
        k.high = 67;
        auto r = regenerateRegion(c, spec(c, 0, k), toy);
        CHECK(r);
        for (const auto& n : fresh(c, 0)) CHECK(n.pitch == 65 || n.pitch == 66);  // 41 + 24, 66
        CHECK(r.value().controlsLeftOutRange == 4 * 16);  // 95 (59, 71) has no octave in 64..67
    }
    // A range on a drum part is not applied.
    {
        Composition c = base;
        InfillControls k;
        k.low = 60;
        k.high = 71;
        auto r = regenerateRegion(c, spec(c, 1, k), toy);
        CHECK(r);
        CHECK(r.value().controlsFolded == 0 && r.value().controlsLeftOutRange == 0);
        bool sawOutside = false;
        for (const auto& n : fresh(c, 1)) sawOutside = sawOutside || n.pitch < 60 || n.pitch > 71;
        CHECK(sawOutside);
    }

    // US2: density, one value and one per bar.
    const auto perBar = [](const Composition& c, const std::vector<Note>& ns) {
        std::map<int, int> m;
        for (const auto& n : ns) ++m[c.timeMap.tickToBar(n.start).bar];
        return m;
    };
    {
        Composition c = base;
        InfillControls k;
        k.density = {3};
        auto r = regenerateRegion(c, spec(c, 0, k), toy);
        CHECK(r);
        for (int bar = kStart; bar < kEnd; ++bar) CHECK(perBar(c, fresh(c, 0))[bar] <= 3);
        CHECK(r.value().controlsLeftOutDensity > 0);
        for (const auto& n : fresh(c, 0)) CHECK(c.timeMap.tickToBar(n.start).tickInBar == 0);  // the beat-1 chord is kept first
    }
    {
        Composition c = base;
        InfillControls k;
        k.density = {1, 2, 3, 0};
        auto r = regenerateRegion(c, spec(c, 0, k), toy);
        CHECK(r);
        auto m = perBar(c, fresh(c, 0));
        CHECK(m[2] <= 1 && m[3] <= 2 && m[4] <= 3 && m[5] == 0);
        CHECK(m[2] == 1 && m[4] == 3);
    }
    // Busyness 0.25 = 4 of 16 positions: the four beats.
    {
        Composition c = base;
        InfillControls k;
        k.busyness = 0.25;
        auto r = regenerateRegion(c, spec(c, 0, k), toy);
        CHECK(r);
        std::map<int, std::set<Tick>> positions;
        for (const auto& n : fresh(c, 0)) {
            const auto bp = c.timeMap.tickToBar(n.start);
            positions[bp.bar].insert(bp.tickInBar);
        }
        for (int bar = kStart; bar < kEnd; ++bar) {
            CHECK(positions[bar].size() <= 4);
            for (Tick t : positions[bar]) CHECK(t % 480 == 0);
        }
        CHECK(r.value().controlsLeftOutBusyness > 0);
    }
    // Polyphony 1: at each new note's start at most one note of the part sounds (the locked kept note counts).
    {
        Composition c = base;
        InfillControls k;
        k.polyphony = 1;
        auto r = regenerateRegion(c, spec(c, 0, k), toy);
        CHECK(r);
        CHECK(r.value().controlsLeftOutPolyphony > 0);
        const auto& notes = c.tracks[0].notes;
        for (const auto& n : fresh(c, 0)) {
            int sounding = 0;
            for (const auto& o : notes)
                if (o.start <= n.start && o.end() > n.start) ++sounding;
            CHECK(sounding <= 1);
        }
        const Tick lockedStart = c.timeMap.barToTick(3);
        for (const auto& n : fresh(c, 0)) CHECK(!(n.start >= lockedStart && n.start < lockedStart + 960));
    }

    // Invalid controls refused with the song unchanged.
    const auto refused = [&](InfillControls k) {
        Composition c = base;
        auto r = regenerateRegion(c, spec(c, 0, k), toy);
        return !r && r.error().code == "regen.bad_controls" && c.tracks == base.tracks;
    };
    { InfillControls k; k.low = 70; k.high = 60; CHECK(refused(k)); }
    { InfillControls k; k.low = 60; CHECK(refused(k)); }
    { InfillControls k; k.low = -1; k.high = 60; CHECK(refused(k)); }
    { InfillControls k; k.low = 60; k.high = 128; CHECK(refused(k)); }
    { InfillControls k; k.polyphony = 0; CHECK(refused(k)); }
    { InfillControls k; k.density = {-1}; CHECK(refused(k)); }
    { InfillControls k; k.density = {1, 2}; CHECK(refused(k)); }
    { InfillControls k; k.busyness = 1.5; CHECK(refused(k)); }
    { InfillControls k; k.busyness = -0.1; CHECK(refused(k)); }

    std::printf("infill_controls_check: OK\n");
    return 0;
}
