// MG-894 Qt-free check core.r6_energy_velocity_monotone: a section ENERGY scales note velocities as docs/mgl/grammar.md
// says. Hand-built fixtures only (tests/fixtures/mgl/energy; never the plan item 004 songs, E03 output or the sealed holdout).
//   core FIXTURE_DIR             grid 0.0..1.0: section and per-track mean velocity strictly increasing, no note at 1 or
//                                127, pitched notes non-decreasing, only velocities change; rising and falling ramps; ramp
//                                start equals the constant start; neutral plans keep their pinned hashes; factor values.
//   hashes FIXTURE_DIR           print the composition hashes of the neutral plans (used to pin them, T011).
//   smf EXPORT_DIR FIXTURE_DIR   the 11 MIDI files `studio export` wrote (e<NN>.mid, NN = 00..10): file and per-track
//                                means of note-on velocities strictly increasing and equal to the core-compiled means.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

namespace {
using namespace mg;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// Composition hashes of the neutral plans, recorded from the build before MG-894 (T011). They must not change.
const char* const kPinnedNoEnergy = "60a6e67a4d45685b6f97d0f0a5fab16b0b819defa4e881662cc424b2d27d066a";
const char* const kPinnedEnergy05 = "bf5043914d827a58d8bad83fc4335887a021aca5af4a38bcc596ac40dde4c8a9";
const char* const kPinnedRamp05 = "04a9e0ebc42546b3760db6b3e4d5e30312b21d6131387217a27798b5f0a2d606";

std::string readText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

std::string plan(const std::string& dir, const char* file, const std::string& energyItem) {
    std::string t = readText(dir + "/energy/" + file);
    const std::string key = "@ENERGY@";
    const auto at = t.find(key);
    if (at == std::string::npos) return {};
    t.replace(at, key.size(), energyItem);
    return t;
}

std::optional<Composition> compileText(const std::string& text, const std::string& what) {
    auto p = mgl::parseText(text);
    if (!p.ok()) {
        check(false, what + " parses");
        return std::nullopt;
    }
    auto r = mgl::compile(*p.document);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::printf("mgl: %s %s\n", d.code.c_str(), d.message.c_str());
        check(false, what + " compiles");
        return std::nullopt;
    }
    return r.composition;
}

std::string hashOf(const Composition& c) { return sha256Hex(toJson(c).dump()); }

std::string gridItem(int step) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "; ENERGY %.1f", step / 10.0);
    return buf;
}

struct Means {
    double all = 0.0;
    std::map<std::string, double> perTrack;
};

Means meansOf(const Composition& c) {
    Means m;
    double sum = 0.0;
    std::size_t n = 0;
    for (const auto& t : c.tracks) {
        double ts = 0.0;
        for (const auto& note : t.notes) ts += note.velocity;
        if (!t.notes.empty()) m.perTrack[t.name] = ts / double(t.notes.size());
        sum += ts;
        n += t.notes.size();
    }
    m.all = n ? sum / double(n) : 0.0;
    return m;
}

// Same tracks and notes except velocity; the drum track's pattern depends on the energy by design (MG-653 thresholds),
// so it is compared only when withDrums is set.
bool sameExceptVelocity(const Composition& a, const Composition& b, bool withDrums = false) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const auto& x = a.tracks[i];
        const auto& y = b.tracks[i];
        if (!withDrums && x.role == TrackRole::Drums && y.role == TrackRole::Drums && x.name == y.name) continue;
        if (x.name != y.name || x.channel != y.channel || x.notes.size() != y.notes.size()) return false;
        for (std::size_t j = 0; j < x.notes.size(); ++j) {
            Note u = x.notes[j], v = y.notes[j];
            u.velocity = v.velocity = 0;
            if (!(u == v)) return false;
        }
    }
    return true;
}

std::vector<Composition> grid(const std::string& dir) {
    std::vector<Composition> out;
    for (int s = 0; s <= 10; ++s) {
        auto c = compileText(plan(dir, "grid.mgl.in", gridItem(s)), "grid" + gridItem(s));
        if (!c) return {};
        out.push_back(std::move(*c));
    }
    return out;
}

int runCore(const std::string& dir) {
    // US1: the grid.
    const auto g = grid(dir);
    check(g.size() == 11, "11 grid plans compile");
    if (g.size() == 11) {
        std::vector<Means> m;
        for (const auto& c : g) m.push_back(meansOf(c));
        for (int s = 0; s <= 10; ++s) {
            std::printf("energy %.1f: mean %.3f", s / 10.0, m[s].all);
            for (const auto& [name, v] : m[s].perTrack) std::printf(" %s %.3f", name.c_str(), v);
            std::printf("\n");
            for (const auto& t : g[s].tracks)
                for (const auto& n : t.notes) check(n.velocity > 1 && n.velocity < 127, "grid" + gridItem(s) + " " + t.name + " note clamped at 1 or 127");
            check(sameExceptVelocity(g[s], g[5]), "grid" + gridItem(s) + " changes pitched notes beyond velocity against ENERGY 0.5");
        }
        for (int s = 0; s < 10; ++s) {
            check(m[s + 1].all > m[s].all, "section mean not strictly higher at" + gridItem(s + 1) + " than at" + gridItem(s));
            for (const auto& [name, v] : m[s].perTrack)
                check(m[s + 1].perTrack[name] > v, name + " mean not strictly higher at" + gridItem(s + 1) + " than at" + gridItem(s));
            for (std::size_t ti = 0; ti < g[s].tracks.size(); ++ti) {
                const auto& t = g[s].tracks[ti];
                if (t.name == "KIT") continue;  // the drum pattern is energy-dependent (MG-653 thresholds); pitched tracks are not
                for (std::size_t j = 0; j < t.notes.size() && j < g[s + 1].tracks[ti].notes.size(); ++j)
                    check(g[s + 1].tracks[ti].notes[j].velocity >= t.notes[j].velocity, t.name + " note softer at" + gridItem(s + 1));
            }
        }
    }
    // US2: rising and falling ramps on identical repeated notes; the ramp starts at a's loudness.
    auto barMeans = [](const Composition& c, Tick bar) {
        std::vector<double> sums(4, 0.0), counts(4, 0.0);
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) {
                const auto b = static_cast<std::size_t>(n.start / bar);
                if (b < 4) { sums[b] += n.velocity; counts[b] += 1.0; }
            }
        return std::make_pair(sums[0] / std::max(1.0, counts[0]), sums[3] / std::max(1.0, counts[3]));
    };
    auto up = compileText(plan(dir, "ramp.mgl.in", "; ENERGY 0.1 TO 0.9"), "ramp up");
    auto down = compileText(plan(dir, "ramp.mgl.in", "; ENERGY 0.9 TO 0.1"), "ramp down");
    auto rampStart = compileText(plan(dir, "ramp.mgl.in", "; ENERGY 0.2 TO 0.8"), "ramp 0.2 TO 0.8");
    auto constStart = compileText(plan(dir, "ramp.mgl.in", "; ENERGY 0.2"), "constant 0.2");
    if (up && down && rampStart && constStart) {
        const Tick bar = up->timeMap.ticksPerBar(1);
        const auto& un = up->tracks.at(0).notes;
        const auto& dn = down->tracks.at(0).notes;
        check(un.size() == 16 && dn.size() == 16, "ramp plans play 16 quarter notes");
        for (std::size_t j = 1; j < un.size(); ++j) check(un[j].velocity >= un[j - 1].velocity, "rising ramp note " + std::to_string(j) + " softer");
        for (std::size_t j = 1; j < dn.size(); ++j) check(dn[j].velocity <= dn[j - 1].velocity, "falling ramp note " + std::to_string(j) + " louder");
        const auto [u0, u3] = barMeans(*up, bar);
        const auto [d0, d3] = barMeans(*down, bar);
        std::printf("ramp 0.1 TO 0.9: first bar %.3f last bar %.3f; ramp 0.9 TO 0.1: first bar %.3f last bar %.3f\n", u0, u3, d0, d3);
        check(u3 > u0, "rising ramp: last bar not louder than the first");
        check(d3 < d0, "falling ramp: last bar not softer than the first");
        check(!rampStart->tracks.at(0).notes.empty() && !constStart->tracks.at(0).notes.empty() &&
                  rampStart->tracks.at(0).notes.front().velocity == constStart->tracks.at(0).notes.front().velocity,
              "ramp 0.2 TO 0.8 does not start at the loudness of a constant ENERGY 0.2");
    }
    // US3: neutral plans keep their pinned hashes (no ENERGY, ENERGY 0.5, ENERGY 0.5 TO 0.8).
    auto none = compileText(plan(dir, "grid.mgl.in", ""), "no ENERGY");
    auto half = compileText(plan(dir, "grid.mgl.in", "; ENERGY 0.5"), "ENERGY 0.5");
    auto halfRamp = compileText(plan(dir, "grid.mgl.in", "; ENERGY 0.5 TO 0.8"), "ENERGY 0.5 TO 0.8");
    if (none && half && halfRamp) {
        check(hashOf(*none) == kPinnedNoEnergy, "no-ENERGY plan hash changed: " + hashOf(*none));
        check(hashOf(*half) == kPinnedEnergy05, "ENERGY 0.5 plan hash changed: " + hashOf(*half));
        check(hashOf(*halfRamp) == kPinnedRamp05, "ENERGY 0.5 TO 0.8 plan hash changed: " + hashOf(*halfRamp));
        // Pitched tracks are note-for-note equal (the factor is 1 at 0.5); a drum engine plays its default pattern energy
        // without a section ENERGY and 0.5 with it (MG-653), which this feature does not change.
        check(sameExceptVelocity(*none, *half), "no ENERGY and ENERGY 0.5 differ beyond velocity on pitched tracks");
        for (std::size_t i = 0; i < none->tracks.size() && i < half->tracks.size(); ++i)
            if (none->tracks[i].role != TrackRole::Drums)
                check(none->tracks[i].notes == half->tracks[i].notes, "no ENERGY and ENERGY 0.5 notes differ on " + none->tracks[i].name);
    }
    // FR-007: the factor changes velocities only (applied to every note of the compiled ENERGY 0.5 song at several energies).
    if (half) {
        for (const auto& [a, b] : std::vector<std::pair<double, double>>{{0.0, 0.0}, {1.0, 1.0}, {0.1, 0.9}, {0.9, 0.2}}) {
            Composition c = *half;
            for (auto& t : c.tracks) mgl::applySectionEnergy(t.notes, 0, c.timeMap.ticksPerBar(1) * 4, a, b);
            check(sameExceptVelocity(c, *half, true), "applySectionEnergy changed more than velocities");
        }
    }
    // US4: the factor values the grammar states (0.75 / 1 / 1.25 at energy 0 / 0.5 / 1) on a velocity-80 note.
    for (const auto& [e, want] : std::vector<std::pair<double, int>>{{0.0, 60}, {0.5, 80}, {1.0, 100}}) {
        std::vector<Note> v(1);
        v[0].start = 0;
        v[0].velocity = 80;
        mgl::applySectionEnergy(v, 0, 1920, e, e);
        check(v[0].velocity == want, "factor at energy " + std::to_string(e) + " gives " + std::to_string(v[0].velocity) + ", want " + std::to_string(want));
    }
    {  // clamp
        std::vector<Note> v(2);
        v[0].velocity = 120;
        v[1].velocity = 1;
        mgl::applySectionEnergy(v, 0, 1920, 1.0, 1.0);
        check(v[0].velocity == 127, "velocity 120 at energy 1 not clamped to 127");
        mgl::applySectionEnergy(v, 0, 1920, 0.0, 0.0);
        check(v[1].velocity == 1, "velocity 1 at energy 0 not kept at 1");
    }
    if (failures) {
        std::printf("r6_energy_velocity_monotone_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_energy_velocity_monotone_check: OK\n");
    return 0;
}

int runHashes(const std::string& dir) {
    for (const char* item : {"", "; ENERGY 0.5", "; ENERGY 0.5 TO 0.8"}) {
        auto c = compileText(plan(dir, "grid.mgl.in", item), item);
        if (c) std::printf("'%s' %s\n", item, hashOf(*c).c_str());
    }
    return failures ? 1 : 0;
}

int runSmf(const std::string& exportDir, const std::string& dir) {
    const auto g = grid(dir);
    check(g.size() == 11, "11 grid plans compile");
    std::vector<double> fileMeans;
    std::vector<std::map<int, double>> trackMeans;
    for (int s = 0; s <= 10 && g.size() == 11; ++s) {
        char name[32];
        std::snprintf(name, sizeof name, "/e%02d.mid", s);
        const std::string bytesText = readText(exportDir + name);
        std::vector<std::uint8_t> bytes(bytesText.begin(), bytesText.end());
        auto smf = midi::readSmf(bytes);
        if (!smf.ok()) {
            check(false, std::string("exported ") + name + " reads: " + smf.error().message);
            return 1;
        }
        double sum = 0.0;
        std::size_t n = 0;
        std::map<int, double> per;
        std::map<int, std::size_t> perN;
        for (std::size_t ti = 0; ti < smf.value().tracks.size(); ++ti)
            for (const auto& ev : smf.value().tracks[ti].events)
                if (ev.kind() == 0x90 && ev.data.size() >= 2 && ev.data[1] > 0) {
                    sum += ev.data[1];
                    ++n;
                    per[int(ti)] += ev.data[1];
                    ++perN[int(ti)];
                }
        for (auto& [t, v] : per) v /= double(perN[t]);
        const double mean = n ? sum / double(n) : 0.0;
        const Means core = meansOf(g[s]);
        std::printf("export energy %.1f: file mean %.3f (core %.3f), %zu note-ons\n", s / 10.0, mean, core.all, n);
        check(std::fabs(mean - core.all) < 1e-9, std::string("exported ") + name + " mean differs from the compiled song");
        fileMeans.push_back(mean);
        trackMeans.push_back(per);
    }
    for (std::size_t s = 0; s + 1 < fileMeans.size(); ++s) {
        check(fileMeans[s + 1] > fileMeans[s], "exported mean not strictly higher at step " + std::to_string(s + 1));
        check(trackMeans[s + 1].size() == trackMeans[s].size(), "exported track count changed at step " + std::to_string(s + 1));
        for (const auto& [t, v] : trackMeans[s])
            check(trackMeans[s + 1][t] > v, "exported MIDI track " + std::to_string(t) + " mean not strictly higher at step " + std::to_string(s + 1));
    }
    check(fileMeans.size() == 11, "11 exported files read");
    if (failures) {
        std::printf("r6_energy_velocity_monotone_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_energy_velocity_monotone_check: OK smf\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_energy_velocity_monotone_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "core" && argc == 3) return runCore(argv[2]);
    if (mode == "hashes" && argc == 3) return runHashes(argv[2]);
    if (mode == "smf" && argc == 4) return runSmf(argv[2], argv[3]);
    std::printf("usage: r6_energy_velocity_monotone_check core FIXTURE_DIR | hashes FIXTURE_DIR | smf EXPORT_DIR FIXTURE_DIR\n");
    return 2;
}
