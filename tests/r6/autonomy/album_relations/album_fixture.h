#pragma once
// MG-759 (R6-100) shared support of core.r6_album_relations and core.r6_album_seams: loads a fixture album
// (tests/r6/autonomy/album_relations/albums/<name>.json) built from the R6-004 songs
// (tests/fixtures/r6/main/songs/main-NN.mgl compiled at seed 1, as `studio album add-track` compiles them) and applies
// its planted changes:
//   {"songs": ["main-01", ...], "relations": <mg.album.relations/1> (optional),
//    "plants": [{"song": N (1-based), "op": "transpose", "semitones": S}
//               {"song": N, "op": "tempo", "bpm": B}                     every tempo of the song set to B
//               {"song": N, "op": "declared_key", "tonic": T, "scale": "major"}   the declared key field only
//               {"song": N, "op": "shift_opening", "semitones": S, "bars": K}     notes starting in the first K bars
//               {"song": N, "op": "truncate", "bars": K}]}                         keep only the first K bars
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace mg::reltest {

namespace fs = std::filesystem;
inline constexpr std::uint64_t kSeed = 1;

inline std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

inline std::optional<Composition> compileSong(const fs::path& file) {
    auto parsed = mgl::parseAny(readText(file));
    if (!parsed.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = kSeed;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.ok()) return std::nullopt;
    return *compiled.composition;
}

struct FixtureAlbum {
    std::string name;
    std::vector<std::string> ids;
    std::vector<Composition> songs;
    std::optional<album::RelationPlan> plan;
    std::string error;  // load problem ("" = loaded)
    std::vector<analysis::SongInput> inputs() const {
        std::vector<analysis::SongInput> v;
        for (std::size_t i = 0; i < songs.size(); ++i) v.push_back({ids[i], &songs[i]});
        return v;
    }
};

inline void plant(Composition& c, const Json& p) {
    const std::string op = p["op"].asString();
    if (op == "transpose" || op == "shift_opening") {
        const int s = static_cast<int>(p["semitones"].asInt());
        const Tick limit = op == "shift_opening" ? c.timeMap.barToTick(static_cast<int>(p["bars"].asInt())) : Tick(-1);
        for (auto& t : c.tracks) {
            if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel) continue;
            for (auto& n : t.notes)
                if (limit < 0 || n.start < limit) n.pitch = std::clamp(n.pitch + s, 0, 127);
        }
        if (op == "transpose") {
            for (auto& ch : c.chords) {
                ch.root = ((ch.root + s) % 12 + 12) % 12;
                for (auto& q : ch.pitchClasses) q = ((q + s) % 12 + 12) % 12;
                if (ch.bass >= 0) ch.bass = ((ch.bass + s) % 12 + 12) % 12;
            }
            c.key.tonic = ((c.key.tonic + s) % 12 + 12) % 12;
        }
    } else if (op == "tempo") {
        const double bpm = p["bpm"].asDouble();
        std::vector<Tick> ticks;
        for (const auto& t : c.timeMap.tempos()) ticks.push_back(t.tick);
        for (Tick t : ticks) c.timeMap.setTempo(t, bpm);
    } else if (op == "declared_key") {
        c.key = KeySignature{static_cast<int>(p["tonic"].asInt()), p["scale"].asString()};
        c.keyChanges.clear();
    } else if (op == "truncate") {
        const Tick end = c.timeMap.barToTick(static_cast<int>(p["bars"].asInt()));
        for (auto& t : c.tracks) {
            std::vector<Note> kept;
            for (auto n : t.notes)
                if (n.start < end) {
                    n.duration = std::min(n.duration, end - n.start);
                    kept.push_back(n);
                }
            t.notes = kept;
        }
        std::vector<Section> secs;
        for (auto s : c.sections) {
            if (s.startBar >= static_cast<int>(p["bars"].asInt())) continue;
            s.bars = std::min(s.bars, static_cast<int>(p["bars"].asInt()) - s.startBar);
            secs.push_back(s);
        }
        c.sections = secs;
    }
}

inline FixtureAlbum loadAlbum(const fs::path& albumsDir, const fs::path& songsDir, const std::string& name) {
    FixtureAlbum a;
    a.name = name;
    auto j = Json::parse(readText(albumsDir / (name + ".json")));
    if (!j.ok()) {
        a.error = name + ": album fixture does not parse";
        return a;
    }
    for (const auto& s : j.value()["songs"].asArray()) {
        auto c = compileSong(songsDir / (s.asString() + ".mgl"));
        if (!c) {
            a.error = name + ": song " + s.asString() + " does not compile";
            return a;
        }
        a.ids.push_back(s.asString());
        a.songs.push_back(*c);
    }
    if (j.value().contains("plants"))
        for (const auto& p : j.value()["plants"].asArray()) {
            const auto k = static_cast<std::size_t>(p["song"].asInt());
            if (k < 1 || k > a.songs.size()) {
                a.error = name + ": plant names song " + std::to_string(k);
                return a;
            }
            plant(a.songs[k - 1], p);
        }
    if (j.value().contains("relations")) {
        auto plan = album::parseRelationPlan(j.value()["relations"]);
        if (!plan.ok()) {
            a.error = name + ": relation plan refused: " + plan.error().code;
            return a;
        }
        a.plan = plan.value();
    }
    return a;
}

}  // namespace mg::reltest
