#pragma once
// MG-703 test fixtures: frozen R6-004 songs (tests/fixtures/r6/main/songs) compiled with seed 20261203, a five-note test
// motif and helpers that plant it, in a given form, on a new track at a given 1-based bar.
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace motiffix {

inline std::optional<mg::Composition> compileSong(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    auto r = mg::mgl::parseAny(ss.str());
    if (!r.ok()) return std::nullopt;
    mg::mgl::CompileOptions o;
    o.seed = 20261203;
    auto c = mg::mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

// The test motif: C4 E4 D4 G4 F4, rhythm quarter, eighth, eighth, quarter, half (in quarters x 2: 2 1 1 2 4).
inline const std::vector<int> kPitches = {60, 64, 62, 67, 65};
inline const std::vector<int> kHalfQuarters = {2, 1, 1, 2, 4};

// Motif notes at tick 0 for the given ppq.
inline std::vector<mg::Note> motifNotes(int ppq, const std::vector<int>& pitches = kPitches, const std::vector<int>& halves = kHalfQuarters) {
    std::vector<mg::Note> out;
    mg::Tick t = 0;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        mg::Note n;
        n.start = t;
        n.duration = static_cast<mg::Tick>(halves[i]) * ppq / 2;
        n.pitch = pitches[i];
        n.velocity = 90;
        out.push_back(n);
        t += n.duration;
    }
    return out;
}

// Appends `notes` (relative ticks) to the track named `name` (created as a lead on channel 4 when missing) at 1-based bar.
inline void plant(mg::Composition& c, const std::string& name, const std::vector<mg::Note>& notes, int bar) {
    mg::Track* tr = nullptr;
    for (auto& t : c.tracks)
        if (t.name == name) tr = &t;
    if (!tr) {
        mg::Track t;
        t.name = name;
        t.role = mg::TrackRole::Lead;
        t.channel = 4;
        mg::StableId maxId = 0;
        for (const auto& x : c.tracks) maxId = std::max(maxId, x.id);
        t.id = maxId + 1;
        c.tracks.push_back(t);
        tr = &c.tracks.back();
    }
    const mg::Tick at = c.timeMap.barToTick(bar - 1);
    for (auto n : notes) {
        n.start += at;
        tr->notes.push_back(n);
    }
}

}  // namespace motiffix
