// MG-1523 core.midi_format0: a song joined into one MIDI track keeps its notes, tempo, metre, key and section names, and is
// refused when one track could not say which of two notes ends.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using NoteRow = std::tuple<int, int, Tick, Tick, int>;  // channel, key, start, end, velocity

Track part(Composition& c, const std::string& name, int channel, const std::vector<std::tuple<Tick, Tick, int, int>>& notes) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = channel;
    for (const auto& [start, length, key, velocity] : notes) t.notes.push_back({c.allocateId(), start, length, key, velocity});
    return t;
}
Composition song() {
    Composition c;
    c.title = "Show";
    c.sections.push_back({"intro", "a", 0, 2});
    c.sections.push_back({"drop", "b", 2, 2});
    c.timeMap.setTempoMicros(0, 400000);
    c.timeMap.setTempoMicros(3840, 600000);
    c.timeMap.setMeter(2, 3, 4);
    c.tempoDeclared = true;
    c.tracks.push_back(part(c, "Bass", 0, {{0, 480, 36, 90}, {480, 480, 36, 80}}));
    c.tracks.push_back(part(c, "Lead", 1, {{0, 960, 60, 100}, {960, 240, 64, 70}}));
    c.tracks.push_back(part(c, "KIT", 9, {{0, 60, 36, 110}}));
    return c;
}
// Read from the bytes: the first note that starts on a key is the first that ends.
std::vector<NoteRow> notesOf(const midi::SmfFile& f) {
    std::vector<NoteRow> rows;
    for (const auto& t : f.tracks) {
        std::map<std::pair<int, int>, std::vector<std::pair<Tick, int>>> open;
        for (const auto& e : t.events) {
            if (e.isMeta() || e.isSysEx() || (e.kind() != 0x90 && e.kind() != 0x80)) continue;
            auto& waiting = open[{e.channel(), e.data[0]}];
            if (e.kind() == 0x90 && e.data[1] > 0) {
                waiting.push_back({e.tick, e.data[1]});
            } else if (!waiting.empty()) {
                rows.emplace_back(e.channel(), e.data[0], waiting.front().first, e.tick, waiting.front().second);
                waiting.erase(waiting.begin());
            }
        }
    }
    std::sort(rows.begin(), rows.end());
    return rows;
}
// The meta events other than part names and end markers, as (tick, type, data).
std::vector<std::tuple<Tick, int, std::string>> metaOf(const midi::RawTrack& t) {
    std::vector<std::tuple<Tick, int, std::string>> rows;
    for (const auto& e : t.events)
        if (e.isMeta() && e.metaType != 0x2F) rows.emplace_back(e.tick, e.metaType, std::string(e.data.begin(), e.data.end()));
    std::sort(rows.begin(), rows.end());
    return rows;
}
}  // namespace

MG_TEST_MAIN(midi_format0_check) {
    const Composition c = song();
    const midi::SmfFile many = midi::compositionToSmf(c);
    const auto joined = midi::joinTracks(many, c.timeMap);
    CHECK(joined.ok());
    const auto bytes = midi::writeSmf(joined.value());
    CHECK(bytes.size() > 14 && bytes[9] == 0 && bytes[11] == 1);  // format 0, one track
    const auto one = midi::readSmf(bytes);
    const auto usual = midi::readSmf(midi::writeSmf(many));
    CHECK(one.ok() && usual.ok() && one.value().tracks.size() == 1 && usual.value().tracks.size() == 4);
    CHECK(one.value().division == usual.value().division);
    CHECK(notesOf(one.value()) == notesOf(usual.value()) && notesOf(one.value()).size() == 5);
    CHECK(metaOf(one.value().tracks[0]) == metaOf(usual.value().tracks[0]));  // title, tempo, metre, key, sections; no part names
    int ends = 0;
    for (const auto& e : one.value().tracks[0].events) ends += e.isMeta() && e.metaType == 0x2F ? 1 : 0;
    CHECK(ends == 1 && one.value().tracks[0].events.back().tick == usual.value().tracks[0].events.back().tick);

    // Two parts on one channel: side by side and overlapping in order is fine, one note inside the other is not.
    const auto shared = [&](Tick start, Tick length, int velocity) {
        Composition two = song();
        two.tracks.push_back(part(two, "Lead 2", 1, {{start, length, 60, velocity}}));
        return two;
    };
    Composition fine = shared(480, 960, 90);
    const auto overlap = midi::joinTracks(midi::compositionToSmf(fine), fine.timeMap);
    CHECK(overlap.ok() && notesOf(overlap.value()).size() == 6);
    CHECK(notesOf(midi::readSmf(midi::writeSmf(overlap.value())).value()) == notesOf(midi::readSmf(midi::writeSmf(midi::compositionToSmf(fine))).value()));
    for (const auto& [start, length] : std::vector<std::pair<Tick, Tick>>{{240, 240}, {0, 480}}) {
        const Composition inside = shared(start, length, 90);
        const auto refused = midi::joinTracks(midi::compositionToSmf(inside), inside.timeMap);
        CHECK(!refused.ok() && refused.error().code == "midi.format0_overlap");
        const std::string& m = refused.error().message;
        CHECK(m.find("'Lead' and 'Lead 2'") != std::string::npos && m.find("key 60 on channel 2 in bar 1") != std::string::npos);
    }
    CHECK(c.tracks == song().tracks);
    std::printf("midi_format0_check: OK\n");
    return 0;
}
