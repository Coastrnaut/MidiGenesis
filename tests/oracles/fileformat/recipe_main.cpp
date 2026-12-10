// mg_oracle_recipe (MG-1068): independent check of a MIDI file composed from a first-sketch recipe.
//   mg_oracle_recipe FILE.mid EXPECT.json RECIPE_ID
// EXPECT.json is hand-written from the spec's recipe table (tests/fixtures/recipes/first-sketch-expect.json), never
// from product output. Checks, from the file bytes alone: one named track per expected role and no other note track,
// every note of a pitched track inside its declared range, the tempo, the meter, and the section markers (labels in
// order, each at the tick of its start bar). Prints "recipe oracle ok: <id> tracks=.. notes=.." (exit 0) or one
// MISMATCH line per defect and "recipe oracle FAILED" (exit 1); usage or unreadable input exits 2.
// Independence rule: standard library plus the oracle's own SMF and JSON readers only (governance.oracle_independence).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "../metric_family/json.h"
#include "smf.h"

using namespace oracle;

namespace {

std::string trackName(const std::vector<Event>& events) {
    for (const auto& e : events)
        if (e.kind == EvKind::Meta && e.type == 0x03) return e.data;
    return {};
}

bool hasNotes(const std::vector<Event>& events) {
    for (const auto& e : events)
        if (e.kind == EvKind::NoteOn && e.vel > 0) return true;
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: mg_oracle_recipe FILE.mid EXPECT.json RECIPE_ID\n");
        return 2;
    }
    SmfFile f;
    JValue expect;
    try {
        f = parseSmf(readFileBytes(argv[1]));
        const JValue all = readJsonFile(argv[2]);
        if (!all.has(argv[3])) {
            std::fprintf(stderr, "no expectation for '%s'\n", argv[3]);
            return 2;
        }
        expect = all[argv[3]];
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 2;
    }
    int mismatches = 0;
    auto bad = [&](const std::string& what) {
        std::printf("MISMATCH %s\n", what.c_str());
        ++mismatches;
    };
    if (f.tracks.empty()) {
        std::printf("MISMATCH no tracks\nrecipe oracle FAILED\n");
        return 1;
    }
    const auto& conductor = f.tracks.front();
    // Tempo.
    const auto tempos = tempoList(conductor);
    const double bpm = 60000000.0 / static_cast<double>(tempos.front().second);
    if (std::fabs(bpm - expect["tempo_bpm"].d()) > 0.01) bad("tempo " + std::to_string(bpm) + " expected " + std::to_string(expect["tempo_bpm"].d()));
    if (tempos.size() != 1) bad("tempo changes " + std::to_string(tempos.size()));
    // Meter.
    const auto meters = meterList(conductor);
    if (std::get<1>(meters.front()) != expect["meter"][0].i() || std::get<2>(meters.front()) != expect["meter"][1].i()) bad("meter");
    // Sections: markers in order, each at its start bar.
    std::vector<std::pair<std::int64_t, std::string>> markers;
    for (const auto& e : conductor)
        if (e.kind == EvKind::Meta && e.type == 0x06) markers.emplace_back(e.tick, e.data);
    const JValue& secs = expect["sections"];
    if (markers.size() != secs.size()) bad("section markers " + std::to_string(markers.size()) + " expected " + std::to_string(secs.size()));
    for (std::size_t i = 0; i < markers.size() && i < secs.size(); ++i) {
        const std::int64_t tick = barToTick(secs[i][1].i(), meters, f.division);
        if (markers[i].second != secs[i][0].s() || markers[i].first != tick)
            bad("section " + std::to_string(i) + " '" + markers[i].second + "'@" + std::to_string(markers[i].first) + " expected '" + secs[i][0].s() + "'@" +
                std::to_string(tick));
    }
    // Tracks and ranges.
    std::map<std::string, std::pair<int, int>> ranges;  // pitched: low/high; unpitched: (-1, -1)
    for (std::size_t i = 0; i < expect["tracks"].size(); ++i) {
        const JValue& t = expect["tracks"][i];
        ranges[t["name"].s()] = t.has("low") ? std::make_pair(static_cast<int>(t["low"].i()), static_cast<int>(t["high"].i())) : std::make_pair(-1, -1);
    }
    std::set<std::string> seen;
    std::size_t notes = 0;
    for (std::size_t ti = 1; ti < f.tracks.size(); ++ti) {
        const auto& tr = f.tracks[ti];
        const std::string name = trackName(tr);
        if (!hasNotes(tr)) {
            if (ranges.count(name)) bad("track '" + name + "' has no notes");
            continue;
        }
        if (!ranges.count(name)) {
            bad("unexpected note track '" + name + "'");
            continue;
        }
        if (!seen.insert(name).second) bad("track '" + name + "' appears twice");
        const auto [lo, hi] = ranges.at(name);
        for (const auto& [on, off, key, vel] : noteSpans(tr)) {
            (void)off;
            (void)vel;
            ++notes;
            if (lo >= 0 && (key < lo || key > hi)) bad("track '" + name + "' note " + std::to_string(key) + " at " + std::to_string(on) + " outside " +
                                                      std::to_string(lo) + ".." + std::to_string(hi));
        }
    }
    for (const auto& [name, r] : ranges) {
        (void)r;
        if (!seen.count(name)) bad("missing track '" + name + "'");
    }
    if (mismatches) {
        std::printf("recipe oracle FAILED: %d mismatches\n", mismatches);
        return 1;
    }
    std::printf("recipe oracle ok: %s tracks=%zu notes=%zu\n", argv[3], seen.size(), notes);
    return 0;
}
