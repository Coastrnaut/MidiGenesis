// MG-3550: turning a MIDI file into a song takes a time that grows with the number of events, and the time map gives the same positions
// whether its changes are set at once or one after the other. Files and lists are made here. Links only mg_core.
//   limit  one million events of each kind; the time limit of the test is the check
//   same   200 made lists against a plain search written here
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/time.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::midi;

constexpr int kMany = 1'000'000;

RawEvent meta(Tick tick, int type, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = static_cast<std::uint8_t>(type);
    e.data = std::move(data);
    return e;
}
RawEvent text(Tick tick, int type, const std::string& s) { return meta(tick, type, {s.begin(), s.end()}); }
RawEvent channel(Tick tick, int status, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = static_cast<std::uint8_t>(status);
    e.data = std::move(data);
    return e;
}
RawEvent tempo(Tick tick, std::uint32_t micros) {
    return meta(tick, 0x51, {static_cast<std::uint8_t>(micros >> 16), static_cast<std::uint8_t>(micros >> 8), static_cast<std::uint8_t>(micros)});
}
SmfFile file(std::vector<RawTrack> tracks, int division = 480) {
    SmfFile f;
    f.format = 1;
    f.division = division;
    f.tracks = std::move(tracks);
    return f;
}
std::size_t count(const ImportReport& r, const std::string& code) {
    return static_cast<std::size_t>(std::count_if(r.warnings.begin(), r.warnings.end(), [&](const ImportWarning& w) { return w.code == code; }));
}

int limit() {
    {   // a tempo curve, the second half of the points in a second track before the others
        std::vector<RawTrack> t(2);
        for (int i = 0; i < kMany / 2; ++i) {
            t[0].events.push_back(tempo(10 * i + 5, 400000));
            t[1].events.push_back(tempo(10 * i, 500000));
        }
        ImportReport rep;
        const auto song = smfToComposition(file(std::move(t)), rep);
        CHECK(song.ok() && song.value().timeMap.tempos().size() == static_cast<std::size_t>(kMany));
        CHECK(song.value().timeMap.microsAt(12'347) == 400000 && song.value().timeMap.microsAt(12'342) == 500000);
        CHECK(song.value().timeMap.validate().ok());
    }
    {   // a time signature in every bar, a key signature and a marker in every second one
        std::vector<RawTrack> t(1);
        for (int i = 0; i < kMany; ++i) {
            const Tick bar = Tick{1920} * i;
            t[0].events.push_back(meta(bar, 0x58, {4, 2, 24, 8}));
            if (i % 2) t[0].events.push_back(meta(bar, 0x59, {static_cast<std::uint8_t>(i / 2 % 2), 0}));
            else t[0].events.push_back(text(bar, 0x06, "A"));
        }
        t[0].events.push_back(channel(Tick{1920} * kMany, 0x90, {60, 90}));
        ImportReport rep;
        const auto song = smfToComposition(file(std::move(t)), rep);
        CHECK(song.ok() && song.value().timeMap.meters().size() == static_cast<std::size_t>(kMany));
        CHECK(song.value().keyChanges.size() == static_cast<std::size_t>(kMany / 2) && song.value().sections.size() == static_cast<std::size_t>(kMany / 2));
    }
    {   // key signatures and key texts at one place; no text agrees with a signature
        std::vector<RawTrack> t(1);
        for (int i = 0; i < kMany / 2; ++i) {
            t[0].events.push_back(meta(0, 0x59, {1, 0}));
            t[0].events.push_back(text(0, 0x01, "mg:key D minor"));
        }
        ImportReport rep;
        const auto song = smfToComposition(file(std::move(t)), rep);
        CHECK(song.ok() && song.value().key.tonic == 7 && song.value().key.scale == "major");
        CHECK(count(rep, "import.key_text_ignored") == static_cast<std::size_t>(kMany / 2) && count(rep, "import.key_conflict") == 0);
    }
    {   // the same with texts that agree: none is left over
        std::vector<RawTrack> t(1);
        for (int i = 0; i < kMany / 2; ++i) {
            t[0].events.push_back(meta(0, 0x59, {2, 0}));
            t[0].events.push_back(text(0, 0x01, "mg:key D major"));
        }
        ImportReport rep;
        const auto song = smfToComposition(file(std::move(t)), rep);
        CHECK(song.ok() && song.value().key.tonic == 2 && song.value().key.scale == "major");
        CHECK(count(rep, "import.key_text_ignored") == 0 && count(rep, "import.key_conflict") == 0);
    }
    {   // notes of one pitch that all begin before the first one ends; the first to begin is the first to end
        std::vector<RawTrack> t(1);
        for (int i = 0; i < kMany; ++i) t[0].events.push_back(channel(i, 0x90, {60, 90}));
        for (int i = 0; i < kMany; ++i) t[0].events.push_back(channel(kMany + i, 0x80, {60, 0}));
        ImportReport rep;
        const auto song = smfToComposition(file(std::move(t)), rep);
        CHECK(song.ok() && song.value().tracks.size() == 1 && rep.danglingNoteOns == 0 && rep.unmatchedNoteOffs == 0);
        const std::vector<Note>& notes = song.value().tracks[0].notes;
        CHECK(notes.size() == static_cast<std::size_t>(kMany) && notes.back().start == kMany - 1 && notes.back().duration == kMany);
    }
    {   // controllers, then instrument changes
        std::vector<RawTrack> t(1);
        for (int i = 0; i < kMany; ++i) t[0].events.push_back(channel(0, 0xB0, {7, static_cast<std::uint8_t>(i % 128)}));
        for (int i = 0; i < kMany; ++i) t[0].events.push_back(channel(i, 0xC0, {static_cast<std::uint8_t>(i % 128)}));
        ImportReport rep;
        const auto song = smfToComposition(file(std::move(t)), rep);
        CHECK(song.ok() && song.value().tracks.size() == 1);
        CHECK(song.value().tracks[0].program == 0 && song.value().tracks[0].controls.size() == static_cast<std::size_t>(2 * kMany - 1));
    }
    {   // a place whose bar number is larger than a bar number can be: 2^40 bars of one tick
        std::vector<RawTrack> t(1);
        t[0].events.push_back(meta(0, 0x58, {1, 2, 24, 8}));
        t[0].events.push_back(meta(Tick{1} << 40, 0x59, {1, 0}));
        ImportReport rep;
        const auto song = smfToComposition(file(std::move(t), 1), rep);
        CHECK(song.ok() && song.value().keyChanges.size() == 1 && song.value().keyChanges[0].bar == kLastBar);
        CHECK(count(rep, "import.too_long") == 1);
    }
    std::puts("import_scale_check: limit OK");
    return 0;
}

// The plain way: every change in its list, every question answered by walking it.
struct Plain {
    int ppq;
    std::vector<TempoChange> tempos{{0, 500000}};
    std::vector<MeterChange> meters{{0, 4, 4}};

    void set(const TempoChange& t) {
        for (TempoChange& x : tempos) if (x.tick == t.tick) { x = t; return; }
        tempos.push_back(t);
        std::sort(tempos.begin(), tempos.end(), [](const TempoChange& a, const TempoChange& b) { return a.tick < b.tick; });
    }
    void set(const MeterChange& m) {
        for (MeterChange& x : meters) if (x.bar == m.bar) { x = m; return; }
        meters.push_back(m);
        std::sort(meters.begin(), meters.end(), [](const MeterChange& a, const MeterChange& b) { return a.bar < b.bar; });
    }
    BarPosition at(Tick tick) const {
        int bar = 0;
        for (std::size_t i = 0;;) {
            while (i + 1 < meters.size() && meters[i + 1].bar <= bar) ++i;
            const Tick length = Tick{ppq} * 4 / meters[i].denominator * meters[i].numerator;
            if (tick < length) return {bar, tick};
            tick -= length;
            ++bar;
        }
    }
    std::uint32_t microsAt(Tick tick) const {
        std::uint32_t micros = 0;
        for (const TempoChange& t : tempos) if (t.tick <= tick) micros = t.microsPerQuarter;
        return micros;
    }
};

int same() {
    RandomStream rng(3550);
    for (int round = 0; round < 200; ++round) {
        const int ppq = 480;
        Plain plain{ppq};
        TimeMap single(ppq), bulk(ppq);
        std::vector<TempoChange> tempos;
        std::vector<MeterChange> meters;
        for (int i = rng.range(0, 30); i > 0; --i) {
            tempos.push_back({rng.range(0, 40) * 240, static_cast<std::uint32_t>(rng.range(200000, 900000))});
            meters.push_back({rng.range(0, 12), rng.range(1, 9), 1 << rng.range(0, 4)});
        }
        for (const TempoChange& t : tempos) { plain.set(t); single.setTempoMicros(t.tick, t.microsPerQuarter); }
        for (const MeterChange& m : meters) { plain.set(m); single.setMeter(m.bar, m.numerator, m.denominator); }
        bulk.setTempos(tempos);
        bulk.setMeters(meters);
        for (const TimeMap* map : {&single, &bulk}) {
            CHECK(map->validate().ok() && map->tempos().size() == plain.tempos.size() && map->meters().size() == plain.meters.size());
            for (Tick tick = 0; tick < 60000; tick += 120) {
                const BarPosition want = plain.at(tick), got = map->tickToBar(tick);
                CHECK(got.bar == want.bar && got.tickInBar == want.tickInBar);
                CHECK(map->barToTick(got.bar) + got.tickInBar == tick);
                CHECK(map->microsAt(tick) == plain.microsAt(tick));
            }
            for (int bar = 0; bar < 15; ++bar) {
                MeterChange want = plain.meters[0];
                for (const MeterChange& m : plain.meters) if (m.bar <= bar) want = m;
                const MeterChange got = map->meterAtBar(bar);
                CHECK(got.bar == want.bar && got.numerator == want.numerator && got.denominator == want.denominator);
            }
        }
    }
    // The list of the map itself may be given: nothing changes.
    TimeMap self(480);
    self.setTempos({{480, 400000}, {960, 300000}, {1440, 200000}});
    self.setMeters({{2, 3, 4}, {5, 7, 8}});
    const TimeMap before = self;
    self.setTempos(self.tempos());
    self.setMeters(self.meters());
    CHECK(self.tempos().size() == 4 && self.meters().size() == 3);
    for (Tick tick = 0; tick < 20000; tick += 120) {
        CHECK(self.microsAt(tick) == before.microsAt(tick));
        CHECK(self.tickToBar(tick).bar == before.tickToBar(tick).bar && self.tickToBar(tick).tickInBar == before.tickToBar(tick).tickInBar);
    }
    // An invalid change among many: the error of the single call, and nothing is changed.
    TimeMap map(480);
    bool refused = false;
    try { map.setMeters({{1, 3, 4}, {2, 3, 5}}); } catch (const std::invalid_argument&) { refused = true; }
    CHECK(refused && map.meters().size() == 1);
    refused = false;
    try { map.setTempos({{480, 400000}, {960, 0}}); } catch (const std::out_of_range&) { refused = true; }
    CHECK(refused && map.tempos().size() == 1);
    // The bar number stops; it never turns negative.
    CHECK(map.tickToBar(Tick{1} << 60).bar == kLastBar);
    std::puts("import_scale_check: same OK");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(import_scale_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "limit") return limit();
    if (which == "same") return same();
    std::fprintf(stderr, "usage: import_scale_check limit|same\n");
    return 2;
}
