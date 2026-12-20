// MG-2071: trap and lo-fi hip-hop drum idioms (version mg-2071-v1; specs/2071-mg-2071-evaluation-rhythm-system-create).
// Parts (argument), one per ledger test, each over seeds 1..8 of the preset's default request (profileRequest):
//   ac1 (backlog.cap_0477a.ac01_trap_hihat_roll_at_transition): in every trap song, the last beat of every section that
//       is followed by another section and has closed or pedal hats in a Drums track holds exactly 8 closed hats on the
//       32nd grid; the song's last section ends without that roll; no other hat lies off the sixteenth grid; the
//       metadata carries drum_idioms = mg-2071-v1 (a pop song carries none); the same seed gives the same notes.
//   ac2 (backlog.cap_0477a.ac02_lofi_swing_ratio): in every lo-fi song, each drum onset on the second sixteenth of an
//       eighth-note pair gives first/second in 1.1..1.3 (at least one pair over the seeds), and the preset's groove
//       template at its amount gives a ratio in the same range.
//   ac3 (backlog.cap_0477a.ac03_lofi_late_beat2_snare): in every lo-fi song, every snare near beat 2 of a 4/4 bar lies
//       a 32nd of a beat late and every snare near beat 4 lies on the beat (at least one of each over the seeds).
// Usage: drum_idioms_check ac1|ac2|ac3
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

constexpr int kSeeds = 8;

bool isHat(const Note& n) { return n.pitch == 42 || n.pitch == 44; }
bool isSnare(const Note& n) { return n.pitch == 38 || n.pitch == 40; }

Result<Composition> song(const std::string& preset, int seed) {
    auto p = findGenreProfile(preset);
    if (!p) return p.error();
    return composeSong(profileRequest(p.value(), static_cast<std::uint64_t>(seed)));
}

std::vector<const Track*> drumTracks(const Composition& c) {
    std::vector<const Track*> v;
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Drums) v.push_back(&t);
    return v;
}

int partAc1() {
    int rolls = 0;
    for (int seed = 1; seed <= kSeeds; ++seed) {
        auto r = song("trap", seed);
        CHECK(r.ok());
        const Composition& c = r.value();
        CHECK(c.metadata.count("drum_idioms") == 1 && c.metadata.at("drum_idioms") == "mg-2071-v1");
        CHECK(!c.sections.empty());
        const auto drums = drumTracks(c);
        CHECK(!drums.empty());
        for (const Track* t : drums) {
            std::set<Tick> rollBeats;
            for (std::size_t i = 0; i < c.sections.size(); ++i) {
                const Section& s = c.sections[i];
                const Tick s0 = c.timeMap.barToTick(s.startBar), end = c.timeMap.barToTick(s.startBar + s.bars);
                const Tick beat = c.timeMap.ticksPerBeat(s.startBar + s.bars - 1), from = end - beat, step = beat / 8;
                std::vector<Tick> inBeat;
                bool hats = false;
                for (const auto& n : t->notes) {
                    if (!isHat(n) || n.start < s0 || n.start >= end) continue;
                    hats = true;
                    if (n.start >= from) inBeat.push_back(n.start);
                }
                std::vector<Tick> want;
                for (int k = 0; k < 8; ++k) want.push_back(from + k * step);
                if (i + 1 < c.sections.size()) {
                    if (!hats) continue;
                    CHECK(inBeat == want);
                    for (const auto& n : t->notes)
                        if (isHat(n) && n.start >= from && n.start < end) CHECK(n.pitch == 42);
                    rollBeats.insert(from);
                    ++rolls;
                } else {
                    CHECK(inBeat != want);  // the song end is no section change
                }
            }
            // No hat off the sixteenth grid outside a roll beat (the roll is the only 32nd figure).
            for (const auto& n : t->notes) {
                if (!isHat(n)) continue;
                const auto pos = c.timeMap.tickToBar(n.start);
                const Tick beat = c.timeMap.ticksPerBeat(pos.bar);
                const Tick beatStart = n.start - pos.tickInBar % beat;
                if (rollBeats.count(beatStart)) continue;
                CHECK(pos.tickInBar % (beat / 4) == 0);
            }
        }
        if (seed == 1) {
            auto again = song("trap", 1);
            CHECK(again.ok());
            const auto a = drumTracks(c), b = drumTracks(again.value());
            CHECK(a.size() == b.size());
            for (std::size_t i = 0; i < a.size(); ++i) {
                CHECK(a[i]->notes.size() == b[i]->notes.size());
                for (std::size_t j = 0; j < a[i]->notes.size(); ++j)
                    CHECK(a[i]->notes[j].start == b[i]->notes[j].start && a[i]->notes[j].pitch == b[i]->notes[j].pitch &&
                          a[i]->notes[j].velocity == b[i]->notes[j].velocity);
            }
        }
    }
    CHECK(rolls > 0);
    auto pop = song("pop", 1);
    CHECK(pop.ok() && pop.value().metadata.count("drum_idioms") == 0);
    std::printf("trap rolls over %d seeds: %d\n", kSeeds, rolls);
    std::printf("drum_idioms_check ac1: OK\n");
    return 0;
}

int partAc2() {
    auto prof = findGenreProfile("lofi_hiphop");
    CHECK(prof.ok());
    auto g = findGroove(prof.value().preset.groove);
    CHECK(g.ok() && g.value().stepsPerBeat == 4);
    const double six = 120.0, shift = std::lround(g.value().offsets[1] * prof.value().preset.grooveAmount * six);
    const double templ = (six + shift) / (six - shift);
    std::printf("template %s at %.2f: ratio %.4f\n", prof.value().preset.groove.c_str(), prof.value().preset.grooveAmount, templ);
    CHECK(templ >= 1.1 && templ <= 1.3);
    int pairs = 0;
    double lo = 9.0, hi = 0.0;
    for (int seed = 1; seed <= kSeeds; ++seed) {
        auto r = song("lofi_hiphop", seed);
        CHECK(r.ok());
        const Composition& c = r.value();
        for (const Track* t : drumTracks(c))
            for (const auto& n : t->notes) {
                const auto pos = c.timeMap.tickToBar(n.start);
                const Tick beat = c.timeMap.ticksPerBeat(pos.bar), eighth = beat / 2, sixteenth = beat / 4;
                const Tick off = pos.tickInBar % eighth;
                if (std::abs(static_cast<double>(off - sixteenth)) > sixteenth / 4.0) continue;  // not a second sixteenth
                const double ratio = static_cast<double>(off) / static_cast<double>(eighth - off);
                lo = std::min(lo, ratio);
                hi = std::max(hi, ratio);
                ++pairs;
                CHECK(ratio >= 1.1 && ratio <= 1.3);
            }
    }
    std::printf("swung drum pairs over %d seeds: %d, ratio %.4f..%.4f\n", kSeeds, pairs, lo, hi);
    CHECK(pairs > 0);
    std::printf("drum_idioms_check ac2: OK\n");
    return 0;
}

int partAc3() {
    int late = 0, onGrid = 0;
    for (int seed = 1; seed <= kSeeds; ++seed) {
        auto r = song("lofi_hiphop", seed);
        CHECK(r.ok());
        const Composition& c = r.value();
        CHECK(c.metadata.count("drum_idioms") == 1 && c.metadata.at("drum_idioms") == "mg-2071-v1");
        for (const Track* t : drumTracks(c))
            for (const auto& n : t->notes) {
                if (!isSnare(n)) continue;
                const auto pos = c.timeMap.tickToBar(n.start);
                const auto m = c.timeMap.meterAtBar(pos.bar);
                if (m.numerator != 4 || m.denominator != 4) continue;
                const Tick beat = c.timeMap.ticksPerBeat(pos.bar);
                const Tick d2 = pos.tickInBar - beat, d4 = pos.tickInBar - 3 * beat;
                if (std::abs(static_cast<long long>(d2)) <= beat / 8) {
                    CHECK(d2 == beat / 32);
                    ++late;
                }
                if (std::abs(static_cast<long long>(d4)) <= beat / 8) {
                    CHECK(d4 == 0);
                    ++onGrid;
                }
            }
    }
    std::printf("beat-2 snares late: %d, beat-4 snares on the grid: %d\n", late, onGrid);
    CHECK(late > 0 && onGrid > 0);
    std::printf("drum_idioms_check ac3: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(drum_idioms_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (part == "ac1") return partAc1();
    if (part == "ac2") return partAc2();
    if (part == "ac3") return partAc3();
    std::fprintf(stderr, "usage: drum_idioms_check ac1|ac2|ac3\n");
    return 2;
}
