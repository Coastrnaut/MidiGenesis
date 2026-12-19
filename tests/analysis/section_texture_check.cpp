// MG-1467: section texture trace (role entries and exits beside the count) and the carried MG-1505 AC-1 part
// trajectories, on a planted song of four 4-bar sections: A drums+bass+pad, B drums+bass+strings (same count, pad
// swapped for strings), C nothing, D bass only; plus an empty part. Parts (argument):
//   texture    backlog.cap_0144.ac01_trace_role_entrie_exit_section
//   trajectory backlog.cap_0166.ac01_show_entering_dropped_voice
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/analysis/section_texture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

Track part(const std::string& name, TrackRole role, std::initializer_list<int> bars, const Composition& c) {
    Track t;
    t.name = name;
    t.role = role;
    for (int b : bars) t.notes.push_back({0, c.timeMap.barToTick(b), c.timeMap.ticksPerBeat(b), 60, 90});
    return t;
}

Composition planted() {
    Composition c;
    c.sections = {{"a", "verse", 0, 4}, {"b", "chorus", 4, 4}, {"c", "break", 8, 4}, {"d", "outro", 12, 4}};
    c.tracks.push_back(part("Kit", TrackRole::Drums, {0, 1, 4, 5}, c));
    c.tracks.push_back(part("Bass", TrackRole::Bass, {0, 4, 12, 13}, c));
    c.tracks.push_back(part("Pad", TrackRole::Pad, {0, 2}, c));
    c.tracks.push_back(part("Strings", TrackRole::Strings, {4, 6}, c));
    c.tracks.push_back(part("Spare", TrackRole::Lead, {}, c));
    return c;
}

int partTexture() {
    const Composition c = planted();
    const auto rows = sectionTexture(c);
    CHECK(rows.size() == 4);
    using V = std::vector<TrackRole>;
    CHECK(rows[0].count == 3 && rows[0].entered == (V{TrackRole::Drums, TrackRole::Bass, TrackRole::Pad}) && rows[0].exited.empty());
    // the swap: same count, one entry and one exit
    CHECK(rows[1].count == 3 && rows[1].entered == V{TrackRole::Strings} && rows[1].exited == V{TrackRole::Pad});
    CHECK(rows[2].count == 0 && rows[2].entered.empty() && rows[2].exited == (V{TrackRole::Drums, TrackRole::Bass, TrackRole::Strings}));
    CHECK(rows[3].count == 1 && rows[3].entered == V{TrackRole::Bass} && rows[3].exited.empty());
    const std::string text = sectionTextureText(rows);
    CHECK(text.find("b (bar 5, 4 bars): 3 roles | in: +strings | out: -pad\n") != std::string::npos);
    CHECK(text.find("c (bar 9, 4 bars): 0 roles | in: none | out: -drums -bass -strings\n") != std::string::npos);
    // a pad note ringing from A into B sounds in both, so B's swap becomes an entry only
    Composition ring = planted();
    ring.tracks[2].notes.push_back({0, ring.timeMap.barToTick(3), ring.timeMap.barToTick(5) - ring.timeMap.barToTick(3), 64, 80});
    const auto r2 = sectionTexture(ring);
    CHECK(r2[1].count == 4 && r2[1].entered == V{TrackRole::Strings} && r2[1].exited.empty());
    // a zero-length note sounds where it starts
    Composition zero = planted();
    zero.tracks[4].notes.push_back({0, zero.timeMap.barToTick(8), 0, 70, 80});
    CHECK(sectionTexture(zero)[2].roles == V{TrackRole::Lead});
    // no sections: nothing to trace
    Composition none;
    CHECK(sectionTexture(none).empty() && partTrajectories(none).empty());
    return 0;
}

int partTrajectory() {
    const Composition c = planted();
    const auto p = partTrajectories(c);
    CHECK(p.size() == 5);
    using L = std::vector<std::string>;
    CHECK(p[2].part == "Pad" && p[2].enters == L{"a"} && p[2].drops == L{"b"});
    CHECK(p[3].part == "Strings" && p[3].enters == L{"b"} && p[3].drops == L{"c"});
    CHECK(p[1].part == "Bass" && p[1].enters == (L{"a", "d"}) && p[1].drops == L{"c"});
    CHECK(p[4].sounding == (std::vector<bool>{false, false, false, false}) && p[4].enters.empty() && p[4].drops.empty());
    const std::string text = partTrajectoryText(p);
    CHECK(text.find("Bass (bass): ##.# | enters: a, d | drops: c\n") != std::string::npos);
    CHECK(text.find("Spare (lead): .... | enters: none | drops: none\n") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(section_texture_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if ((which.empty() || which == "texture") && partTexture() != 0) return 1;
    if ((which.empty() || which == "trajectory") && partTrajectory() != 0) return 1;
    std::printf("section_texture_check: OK\n");
    return 0;
}
