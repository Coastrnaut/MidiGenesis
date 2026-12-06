#pragma once
// MG-765 (R6-101) test fixtures: short synthetic songs built in code, with one key, one tempo and four bars of 4/4 (a
// major-scale melody up and down in quarters, plus a whole-note triad track I IV V I), so the key estimated from the
// notes and the realised tempo are known by construction; relation plans (mg.album.relations/1 steps) built in code;
// frozen R6-004 songs compiled at seed 1 as `studio album add-track` compiles them.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace seqfix {

// One synthetic song: tonic pitch class (major), tempo in bpm, melody register (MIDI pitch of the low tonic).
inline mg::Composition song(int tonic, double bpm, int low = 60) {
    mg::Composition c;
    c.title = "seq";
    c.timeMap.setTempo(0, bpm);
    c.key = mg::KeySignature{tonic % 12, "major"};
    const int ppq = c.timeMap.ppq();
    const int scale[] = {0, 2, 4, 5, 7, 9, 11, 12};
    const int base = low + (tonic % 12);
    mg::Track mel;
    mel.id = 1;
    mel.name = "melody";
    mel.role = mg::TrackRole::Lead;
    mel.channel = 0;
    std::vector<int> degrees;
    for (int i = 0; i < 8; ++i) degrees.push_back(scale[i]);
    for (int i = 7; i >= 0; --i) degrees.push_back(scale[i]);
    for (std::size_t i = 0; i < degrees.size(); ++i) {
        mg::Note n;
        n.start = static_cast<mg::Tick>(i) * ppq;
        n.duration = ppq;
        n.pitch = base + degrees[i];
        n.velocity = 90;
        mel.notes.push_back(n);
    }
    mg::Track ch;
    ch.id = 2;
    ch.name = "chords";
    ch.role = mg::TrackRole::Chords;
    ch.channel = 1;
    const int roots[] = {0, 5, 7, 0};
    for (int bar = 0; bar < 4; ++bar)
        for (int iv : {0, 4, 7}) {
            mg::Note n;
            n.start = static_cast<mg::Tick>(bar) * 4 * ppq;
            n.duration = 4 * ppq;
            n.pitch = 48 + (tonic % 12) + roots[bar] + iv;
            n.velocity = 70;
            ch.notes.push_back(n);
        }
    c.tracks = {mel, ch};
    mg::Section s;
    s.label = "a";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections = {s};
    return c;
}

// A plan of `steps` identical steps.
inline mg::album::RelationPlan plan(std::size_t steps, const std::string& key = "free",
                                    const mg::album::TempoRelation& tempo = {},
                                    const std::map<std::string, std::pair<double, double>>& seams = {}) {
    mg::album::RelationPlan p;
    for (std::size_t i = 0; i < steps; ++i) {
        mg::album::PairRelation r;
        r.key = key;
        r.tempo = tempo;
        r.seams = seams;
        p.pairs.push_back(r);
    }
    return p;
}

inline mg::album::TempoRelation band(double lo, double hi) {
    mg::album::TempoRelation t;
    t.relation = "band";
    t.min = lo;
    t.max = hi;
    return t;
}

inline std::optional<mg::Composition> compileSong(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    auto parsed = mg::mgl::parseAny(ss.str());
    if (!parsed.ok()) return std::nullopt;
    mg::mgl::CompileOptions o;
    o.seed = 1;
    auto compiled = mg::mgl::compile(*parsed.document, o);
    if (!compiled.ok()) return std::nullopt;
    return *compiled.composition;
}

}  // namespace seqfix
