// MG-4140 core.lane_pressure_follows_map: when a lane's note map moves a key, the part's key pressure on that key moves with
// it; other keys, other controls and exports without a map stay as they are. specs/4140-mg-4140-lane-export-pressure-follows-map.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/export/lane_export.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::exporter;

ControlEvent pressure(Tick at, int key, int value) { return {at, ControlType::PolyPressure, key, value}; }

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
    c.tracks[0].controls = {pressure(0, 36, 40), pressure(240, 36, 90), pressure(480, 38, 70), {0, ControlType::ChannelPressure, 0, 30}};
    c.tracks.push_back(part(c, "GTR L MUTE", TrackRole::Guitar, 0, {{0, 24}, {480, 26}}));
    c.tracks[1].controls = {pressure(0, 24, 55)};
    return c;
}
const LaneTrack& lane(const LaneSong& s, int number) { return s.lanes[static_cast<std::size_t>(number) - 1]; }
const Track& track(const LaneSong& s, int number) { return s.song.tracks[static_cast<std::size_t>(lane(s, number).track)]; }
std::vector<std::pair<Tick, int>> pressureOn(const std::vector<ControlEvent>& controls, int key) {
    std::vector<std::pair<Tick, int>> out;
    for (const auto& e : controls)
        if (e.type == ControlType::PolyPressure && e.a == key) out.emplace_back(e.tick, e.b);
    return out;
}
// The rule of FR-001 and FR-002, recomputed from the part: every key-pressure event of the part is on the key the map gives
// it (or on its own key when the map has none), with its time and value, and nothing else is on the written track.
bool pressureFollows(const Track& from, const std::map<int, int>& map, const std::vector<ControlEvent>& written) {
    std::vector<ControlEvent> want, got;
    for (ControlEvent e : from.controls)
        if (e.type == ControlType::PolyPressure) {
            if (const auto k = map.find(e.a); k != map.end()) e.a = k->second;
            want.push_back(e);
        }
    for (const auto& e : written)
        if (e.type == ControlType::PolyPressure) got.push_back(e);
    return want == got;
}
}  // namespace

MG_TEST_MAIN(lane_pressure_check) {
    const Composition c = song();
    const auto plain = shippedLayout("industrial-26").value();
    const auto before = buildLaneSong(c, plain);
    CHECK(before.ok());

    // AC-1: with 36=24 the pressure of key 36 is written on 24; 38 has no entry and stays; channel pressure stays.
    auto layout = plain;
    layout.lanes[0].noteMap = {{36, 24}, {35, 24}};
    const auto r = buildLaneSong(c, layout);
    CHECK(r.ok());
    const Track& kick = track(r.value(), 1);
    CHECK((pressureOn(kick.controls, 24) == std::vector<std::pair<Tick, int>>{{0, 40}, {240, 90}}));
    CHECK(pressureOn(kick.controls, 36).empty());
    CHECK((pressureOn(kick.controls, 38) == std::vector<std::pair<Tick, int>>{{480, 70}}));
    bool channel = false;
    for (const auto& e : kick.controls) channel = channel || (e.type == ControlType::ChannelPressure && e.b == 30);
    CHECK(channel);
    CHECK(pressureFollows(c.tracks[0], {{36, 24}, {35, 24}}, kick.controls));
    // The snare lane has no map: its pressure keeps its keys.
    CHECK(pressureFollows(c.tracks[0], {}, track(r.value(), 2).controls));

    // PF-1: the same track with the pressure put back on key 36 (today's order) is rejected.
    std::vector<ControlEvent> planted = kick.controls;
    for (auto& e : planted)
        if (e.type == ControlType::PolyPressure && e.a == 24) e.a = 36;
    CHECK(!pressureFollows(c.tracks[0], {{36, 24}, {35, 24}}, planted));

    // A word-limited entry moves only the parts whose name holds the word, as for notes.
    auto words = plain;
    words.lanes[11].noteMap = {{24, 12, "open"}};
    const auto w = buildLaneSong(c, words);
    CHECK(w.ok() && pressureOn(track(w.value(), 12).controls, 24).size() == 1 && pressureOn(track(w.value(), 12).controls, 12).empty());
    words.lanes[11].noteMap = {{24, 12, "mute"}};
    const auto m = buildLaneSong(c, words);
    CHECK(m.ok() && pressureOn(track(m.value(), 12).controls, 12).size() == 1 && pressureOn(track(m.value(), 12).controls, 24).empty());

    // Two keys of one part mapped to one key keep all their events.
    Composition two = song();
    two.tracks[0].controls.push_back(pressure(960, 35, 20));
    const auto t = buildLaneSong(two, layout);
    CHECK(t.ok() && pressureOn(track(t.value(), 1).controls, 24).size() == 3 && pressureOn(track(t.value(), 1).controls, 35).empty());

    // AC-3: without a map the lane tracks are the same as before, pressure included, and the song is not changed.
    CHECK(c.tracks == song().tracks);
    CHECK(buildLaneSong(c, plain).value().song.tracks == before.value().song.tracks);
    CHECK(pressureFollows(c.tracks[0], {}, track(before.value(), 1).controls));
    std::printf("lane_pressure_check: OK\n");
    return 0;
}
