// MG-673 (R6-013): declared CADENCE targets are met at every declared phrase end and section end, engines receive the
// cadence points in their position-in-form cue, and a cadence point that no pitched ENGINE track realises is flagged
// as declared but not realised. Planted plans: AUTHENTIC, HALF, PLAGAL, DECEPTIVE x keys C_MAJOR, G_MAJOR, F_MAJOR,
// D_MINOR x lead engines contour_arch, phrase_sentence, ne_piecewise_target x seeds 1-5, one 8-bar section over a
// 4-bar harmony (cadence points at the phrase end, bar 4, and the section end, bar 8). Qt-free; every preset.
// Usage: r6_cadence_realised_check [--print-hashes]; prints "r6_cadence_realised_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::mgl;

namespace {

// sha256 of the seed-1 MIDI of each planted plan WITHOUT its CADENCE goal (and without TENSION), from the pre-feature
// build of main 7ab065e2 (spec US2-3, FR-007). Key: "<key>/<type>/<lead>".
const std::map<std::string, std::string> kPreFeature = {
    // filled from `r6_cadence_realised_check --print-hashes` on the pre-feature build
};

CompileResult run(const std::string& text, std::uint64_t seed = 1) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(d).c_str());
        return {};
    }
    CompileOptions o;
    o.seed = seed;
    auto c = compile(*r.document, o);
    if (!c.ok())
        for (const auto& x : c.diagnostics) std::fprintf(stderr, "%s\n", formatDiagnostic(x).c_str());
    return c;
}

std::string scoreSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

int pc(int p) { return ((p % 12) + 12) % 12; }

bool has(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

std::size_t flags(const std::vector<mgl::Diagnostic>& ds, const std::string& path) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) {
        return d.code == kNoEffectCode && d.path == path && d.message.find("declared but not realised") != std::string::npos;
    }));
}

const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

struct Key { const char* name; int tonic; bool minor; };
struct Goal { const char* type; const char* major; const char* minor; };

const std::vector<Key> kKeys = {{"C_MAJOR", 0, false}, {"G_MAJOR", 7, false}, {"F_MAJOR", 5, false}, {"D_MINOR", 2, true}};
const std::vector<Goal> kGoals = {
    {"AUTHENTIC", "I | IV | V | I", "i | iv | V | i"},
    {"HALF", "I | vi | IV | V", "i | VI | iv | V"},
    {"PLAGAL", "I | V | IV | I", "i | V | iv | i"},
    {"DECEPTIVE", "I | IV | V | vi", "i | iv | V | VI"},
};
const std::vector<const char*> kLeads = {"contour_arch", "phrase_sentence", "ne_piecewise_target"};

std::string plan(const Key& k, const Goal& g, const std::string& lead, bool cadence) {
    return std::string("MGL 1\nKEY ") + k.name + "\nTEMPO 100\nSECTION S 8 BARS\nHARMONY { " + (k.minor ? g.minor : g.major) +
           (cadence ? std::string("; CADENCE ") + g.type : std::string()) + " }\n" +
           "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n"
           "TRACK KEYS { ENGINE comp_broken; ROLE PIANO }\n"
           "TRACK LEAD { ENGINE " + lead + "; ROLE LEAD; REGISTER G3..C6 }\n";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_cadence_realised_check, int argc, char** argv) {
    const bool print = argc >= 2 && std::string(argv[1]) == "--print-hashes";
    if (print) {
        for (const auto& k : kKeys)
            for (const auto& g : kGoals)
                for (const char* lead : kLeads) {
                    auto r = run(plan(k, g, lead, false), 1);
                    CHECK(r.ok());
                    std::printf("    {\"%s/%s/%s\", \"%s\"},\n", k.name, g.type, lead, scoreSha(*r.composition).c_str());
                }
        return 0;
    }

    // ---- US2-3: plans without CADENCE and TENSION keep their bytes ----
    CHECK(kPreFeature.size() == kKeys.size() * kGoals.size() * kLeads.size());
    for (const auto& k : kKeys)
        for (const auto& g : kGoals)
            for (const char* lead : kLeads) {
                auto r = run(plan(k, g, lead, false), 1);
                const std::string id = std::string(k.name) + "/" + g.type + "/" + lead;
                CHECK_MSG(r.ok(), id);
                CHECK_MSG(scoreSha(*r.composition) == kPreFeature.at(id), id);
            }

    // ---- US2-1, US2-2, US3-4: every cadence point met for every role with a note there; no false flag ----
    int points = 0, leadHits = 0, bassHits = 0, keysHits = 0;
    for (const auto& k : kKeys)
        for (const auto& g : kGoals) {
            const std::string type = g.type;
            const int t = k.tonic;
            std::vector<int> targets = {t};
            int root = t;
            if (type == "HALF") { targets = {pc(t + 7), pc(t + 2)}; root = pc(t + 7); }
            if (type == "DECEPTIVE") root = pc(t + (k.minor ? 8 : 9));
            for (const char* lead : kLeads)
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    const std::string id = std::string(k.name) + "/" + type + "/" + lead + " seed " + std::to_string(seed);
                    auto r = run(plan(k, g, lead, true), seed);
                    CHECK_MSG(r.ok(), id);
                    CHECK_MSG(flags(r.diagnostics, "/harmonies/0/cadences") == 0, id);
                    const Composition& c = *r.composition;
                    for (int bar : {3, 7}) {  // the goal bar (harmony bar 4) at the phrase end and at the section end
                        const Tick s = c.timeMap.barToTick(bar), e = c.timeMap.barToTick(bar + 1);
                        const std::string at = id + " bar " + std::to_string(bar + 1);
                        ++points;
                        if (const Track* l = track(c, "LEAD")) {
                            const Note* last = nullptr;
                            for (const auto& n : l->notes)
                                if (n.start >= s && n.start < e && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
                            if (last) {
                                CHECK_MSG(has(targets, pc(last->pitch)), at + " lead pitch " + std::to_string(last->pitch));
                                CHECK_MSG(last->end() >= e, at + " lead hold");
                                ++leadHits;
                            }
                        }
                        if (const Track* b = track(c, "BASS")) {
                            const Note* first = nullptr;
                            for (const auto& n : b->notes)
                                if (n.start >= s && n.start < e && (!first || n.start < first->start || (n.start == first->start && n.pitch < first->pitch))) first = &n;
                            if (first) {
                                CHECK_MSG(pc(first->pitch) == root, at + " bass pitch " + std::to_string(first->pitch));
                                ++bassHits;
                            }
                        }
                        if (const Track* kt = track(c, "KEYS")) {
                            Tick onset = -1;
                            for (const auto& n : kt->notes)
                                if (n.start >= s && n.start < e && (onset < 0 || n.start < onset)) onset = n.start;
                            if (onset >= 0) {
                                int top = -1;
                                for (const auto& n : kt->notes)
                                    if (n.start == onset) top = std::max(top, n.pitch);
                                CHECK_MSG(has(targets, pc(top)), at + " keys top " + std::to_string(top));
                                ++keysHits;
                            }
                        }
                    }
                }
        }
    std::printf("cadence points %d: lead met %d, bass met %d, keys met %d (every role with a note there)\n", points, leadHits, bassHits, keysHits);
    CHECK(points == 4 * 4 * 3 * 5 * 2);
    CHECK(leadHits >= points * 9 / 10 && bassHits == points && keysHits == points);

    // ---- US3-3: a cadence point that no pitched ENGINE track realises is flagged ----
    {
        const std::string head = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION S 4 BARS\nHARMONY { I | IV | V | I; CADENCE AUTHENTIC }\n";
        auto empty = run(head + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; IN S { DENSITY 0 } }\nTRACK DR { ENGINE drums_four_on_floor; ROLE DRUMS }\n");
        CHECK(empty.ok());
        CHECK(flags(empty.diagnostics, "/harmonies/0/cadences") == 1);
        for (const auto& d : empty.diagnostics)
            if (d.path == "/harmonies/0/cadences" && d.code == kNoEffectCode)
                CHECK(d.severity == Severity::Warning && d.message.find("CADENCE AUTHENTIC at score bar 4") != std::string::npos);
        // the same plan with a sounding lead: realised, not flagged
        auto sounding = run(head + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK DR { ENGINE drums_four_on_floor; ROLE DRUMS }\n");
        CHECK(sounding.ok() && flags(sounding.diagnostics, "/harmonies/0/cadences") == 0);
        // a register without the tonic: the lead has a note in the cadence chord but cannot meet the target
        auto narrow = run(head + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C#4..A#4 }\n");
        CHECK(narrow.ok());
        CHECK(flags(narrow.diagnostics, "/harmonies/0/cadences") == 1);
    }

    std::puts("r6_cadence_realised_check: OK");
    return 0;
}
