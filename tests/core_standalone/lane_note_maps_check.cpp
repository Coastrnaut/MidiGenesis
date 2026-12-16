// MG-3541 core.lane_note_maps: a lane's note map, range and key switches change the exported track only, and the report
// counts what they did.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/export/lane_export.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::exporter;

Track part(Composition& c, const std::string& name, TrackRole role, int channel, const std::vector<std::pair<Tick, int>>& notes) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    for (const auto& [start, key] : notes) t.notes.push_back({c.allocateId(), start, 100, key, 90});
    return t;
}
Composition song() {
    Composition c;
    c.sections.push_back({"a", "verse", 0, 4});
    c.tracks.push_back(part(c, "KIT", TrackRole::Drums, 9, {{0, 36}, {480, 38}, {960, 35}}));
    c.tracks.push_back(part(c, "GTR L MUTE", TrackRole::Guitar, 0, {{0, 24}, {480, 26}}));
    c.tracks.push_back(part(c, "GTR L OPEN", TrackRole::Guitar, 1, {{960, 40}, {960, 47}, {1440, 40}}));
    return c;
}
const LaneTrack& lane(const LaneSong& s, int number) { return s.lanes[static_cast<std::size_t>(number) - 1]; }
const std::vector<Note>& notes(const LaneSong& s, int number) { return s.song.tracks[static_cast<std::size_t>(lane(s, number).track)].notes; }
bool anyHas(const std::vector<std::string>& lines, const std::string& text) {
    for (const auto& l : lines)
        if (l.find(text) != std::string::npos) return true;
    return false;
}
}  // namespace

MG_TEST_MAIN(lane_note_maps_check) {
    const Composition c = song();
    const auto plain = shippedLayout("industrial-26").value();
    const auto before = buildLaneSong(c, plain);
    CHECK(before.ok());
    CHECK(!lane(before.value(), 1).mapped && !lane(before.value(), 12).range && !lane(before.value(), 12).keySwitches);

    auto layout = plain;
    layout.lanes[0].noteMap = {{36, 24}, {35, 24}};
    layout.lanes[11].range = std::pair{26, 76};
    layout.lanes[11].keySwitches = {{12, "Palm mute", std::nullopt, "mute"}, {14, "Open", Articulation::Normal, ""}};
    const auto r = buildLaneSong(c, layout);
    CHECK(r.ok());
    const LaneSong& s = r.value();

    // Both kick keys arrive on key 24; the snare lane has no map.
    CHECK(lane(s, 1).mapped == 2 && notes(s, 1).size() == 2 && notes(s, 1)[0].pitch == 24 && notes(s, 1)[1].pitch == 24);
    CHECK(!lane(s, 2).mapped && notes(s, 2)[0].pitch == 38);

    // The low C is counted and kept.
    CHECK(lane(s, 12).outOfRange == 1 && lane(s, 12).lowest == 24 && lane(s, 12).highest == 47);
    CHECK(anyHas(laneReportLines(s, false), "out_of_range=1 lowest=C1 highest=B2 allowed=D1-E5"));

    // Mute before the first note (not before the song), open a 32nd before the chord, nothing for the last note.
    std::vector<Note> switches;
    for (const auto& n : notes(s, 12))
        if (n.pitch < 20) switches.push_back(n);
    CHECK(lane(s, 12).keySwitches == 2 && switches.size() == 2);
    CHECK(switches[0].pitch == 12 && switches[0].start == 0 && switches[0].duration == 60 && switches[0].velocity == 100);
    CHECK(switches[1].pitch == 14 && switches[1].start == 900 && switches[1].end() == 960);
    CHECK(notes(s, 12).size() == 7 && lane(s, 12).notes == 5 && s.notesIn == s.notesOut + s.doubled);

    const Json row = laneReportJson(s)["lanes"].asArray()[11];
    CHECK(row["out_of_range"].asInt() == 1 && row["key_switches"].asInt() == 2 && row["lowest"].asInt() == 24);
    CHECK(laneReportJson(s)["lanes"].asArray()[0]["mapped"].asInt() == 2);

    // Without a switch for the open part, the report warns that it keeps the muted sound.
    layout.lanes[11].keySwitches.pop_back();
    const auto half = buildLaneSong(c, layout);
    CHECK(half.ok() && lane(half.value(), 12).keySwitches == 1 && anyHas(half.value().notes, "2 notes or chords have no key switch of their own"));

    // Muted notes with keys of their own: a mute and an open note played together are both written.
    Composition both = song();
    both.tracks[2].notes[0].start = 0;
    both.tracks[2].notes[0].pitch = 24;
    CHECK(buildLaneSong(both, plain).value().doubled == 1);
    layout = plain;
    layout.lanes[11].noteMap = {{24, 12, "mute"}};
    const auto own = buildLaneSong(both, layout);
    CHECK(own.ok() && own.value().doubled == 0 && lane(own.value(), 12).mapped == 1);
    CHECK(notes(own.value(), 12)[0].pitch == 12 && notes(own.value(), 12)[1].pitch == 24);

    // Two kick keys of one part, mapped to one key and struck together, are one note: the longer length, the louder one's force.
    Composition kicks = song();
    kicks.tracks[0].notes = {{901, 0, 30, 36, 80}, {902, 2, 100, 35, 110}, {903, 480, 30, 36, 80}, {904, 482, 30, 36, 80}};
    layout = plain;
    layout.lanes[0].noteMap = {{36, 24}, {35, 24}};
    const auto one = buildLaneSong(kicks, layout);
    CHECK(one.ok() && lane(one.value(), 1).doubled == 1 && lane(one.value(), 1).mapped == 4 && notes(one.value(), 1).size() == 3);
    CHECK(notes(one.value(), 1)[0].start == 0 && notes(one.value(), 1)[0].end() == 102 && notes(one.value(), 1)[0].velocity == 110);
    CHECK(one.value().notesIn == one.value().notesOut + one.value().doubled);
    CHECK(!anyHas(one.value().notes, "end early"));

    // A later note of the other key ends the first one, because both are one key now; the report counts it.
    kicks.tracks[0].notes = {{901, 0, 480, 36, 80}, {902, 240, 100, 35, 110}, {903, 960, 30, 36, 80}};
    const auto cut = buildLaneSong(kicks, layout);
    CHECK(cut.ok() && notes(cut.value(), 1).size() == 3 && anyHas(cut.value().notes, "lane 1 \"Kick\": 1 notes end early, because the note map"));

    // Key switches that could change the sound of a note. `quick` has a muted note and an open one 30 ticks later.
    const auto guitar = [&](const std::vector<std::pair<Tick, int>>& mute, const std::vector<std::pair<Tick, int>>& open, int muteKey, int openKey) {
        Composition g;
        g.sections.push_back({"a", "verse", 0, 4});
        g.tracks.push_back(part(g, "GTR L MUTE", TrackRole::Guitar, 0, mute));
        g.tracks.push_back(part(g, "GTR L OPEN", TrackRole::Guitar, 1, open));
        auto l = plain;
        l.lanes[11].keySwitches = {{muteKey, "Palm mute", std::nullopt, "mute"}, {openKey, "Open", std::nullopt, "open"}};
        return buildLaneSong(g, l).value();
    };
    const auto startsOf = [&](const LaneSong& l, int key) {
        std::vector<Tick> at;
        for (const auto& n : notes(l, 12))
            if (n.pitch == key) at.push_back(n.start);
        return at;
    };
    // 1: the switch of the second note waits until the first has started.
    const LaneSong quick = guitar({{100, 40}}, {{130, 43}}, 12, 14);
    CHECK(startsOf(quick, 12) == std::vector<Tick>{40} && startsOf(quick, 14) == std::vector<Tick>{101});
    CHECK(!anyHas(quick.notes, "come after the note") && !anyHas(quick.notes, "start together"));
    // 2: at the start of the song a low switch key is written before the note, a high one after it.
    CHECK(!anyHas(guitar({{0, 40}}, {}, 12, 14).notes, "come after the note"));
    const LaneSong high = guitar({{0, 40}}, {{960, 40}}, 100, 101);
    CHECK(anyHas(high.notes, "1 key switches come after the note they are for"));
    CHECK(anyHas(guitar({{100, 40}}, {{101, 43}}, 12, 101).notes, "1 key switches come after the note they are for"));
    // 3: a note of the music on a switch key, here without any range in the layout.
    CHECK(anyHas(guitar({{100, 40}}, {{960, 14}}, 12, 14).notes, "1 notes of the music lie on a key that is a key switch"));
    CHECK(!anyHas(quick.notes, "lie on a key"));
    // 4: a muted and an open note at the same moment.
    CHECK(anyHas(guitar({{960, 40}}, {{960, 47}}, 12, 14).notes, "1 notes start together with a note of another playing style"));

    // The song is the same as before, and a layout without these settings gives the same tracks as before.
    CHECK(c.tracks == song().tracks);
    CHECK(buildLaneSong(c, plain).value().song.tracks == before.value().song.tracks);
    std::printf("lane_note_maps_check: OK\n");
    return 0;
}
