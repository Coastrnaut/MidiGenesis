#pragma once
// MG-707 (R6-136) shared helpers of the metamorphic relation checks: load MGL songs, compile them, build small scores.
// Qt-free, offline; reads only the fixture directories given on the command line.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metamorphic_relations.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace mrtest {

inline int failures = 0;
inline void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct Song {
    std::string name;  // file stem
    mg::mgl::Document doc;
    mg::Composition comp;
    bool engineFree = false;
};

inline std::optional<mg::Composition> compileDoc(const mg::mgl::Document& d, std::string* why = nullptr) {
    auto r = mg::mgl::compile(d);
    if (!r.ok()) {
        if (why) {
            for (const auto& x : r.diagnostics)
                if (x.severity == mg::mgl::Severity::Error) { *why = x.code + ": " + x.message; break; }
        }
        return std::nullopt;
    }
    return *r.composition;
}

inline bool isEngineFree(const mg::mgl::Document& d) {
    for (const auto& t : d.tracks) {
        if (t.engine) return false;
        for (const auto& o : t.overrides)
            if (o.engine) return false;
    }
    return true;
}

// Every *.mgl in `dir`, sorted by file name; a song that does not parse or compile is a failure.
inline std::vector<Song> loadSongs(const std::string& dir) {
    std::vector<std::filesystem::path> files;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(dir, ec))
        if (e.is_regular_file() && e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    std::vector<Song> out;
    for (const auto& f : files) {
        std::ifstream in(f, std::ios::binary);
        std::stringstream ss;
        ss << in.rdbuf();
        auto p = mg::mgl::parseText(ss.str());
        if (!p.ok()) {
            check(false, "parse " + f.filename().string());
            continue;
        }
        std::string why;
        auto c = compileDoc(*p.document, &why);
        if (!c) {
            check(false, "compile " + f.filename().string() + " (" + why + ")");
            continue;
        }
        Song s;
        s.name = f.stem().string();
        s.doc = *p.document;
        s.comp = *c;
        s.engineFree = isEngineFree(s.doc);
        out.push_back(std::move(s));
    }
    return out;
}

// In-test score: no sections, four empty leading bars of 4/4 at 100 qpm, a tempo change, three tracks (one drum track
// on channel 9 = MIDI channel 10), notes off the beat, controls, chords and a key change. Written for the project.
inline mg::Composition emptyLeadScore() {
    using namespace mg;
    Composition c;
    c.title = "Empty Lead";
    c.timeMap = TimeMap(480);
    c.timeMap.setTempoMicros(0, 600000);
    c.timeMap.setTempoMicros(480 * 4 * 8, 500000);
    c.key = KeySignature{2, "major"};
    c.keyChanges.push_back(KeyChange{8, KeySignature{9, "minor"}});
    StableId id = 1;
    auto note = [&](Tick s, Tick d, int p, int v) { Note n; n.id = id++; n.start = s; n.duration = d; n.pitch = p; n.velocity = v; return n; };
    Track lead; lead.id = 100; lead.name = "lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 73;
    Track bass; bass.id = 101; bass.name = "bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.program = 33;
    Track kit; kit.id = 102; kit.name = "kit"; kit.role = TrackRole::Drums; kit.channel = kPercussionChannel;
    const Tick bar = 1920;
    for (int b = 4; b < 10; ++b) {
        lead.notes.push_back(note(b * bar + 120, 240, 62 + b, 90));
        lead.notes.push_back(note(b * bar + 960, 480, 66 + b, 80));
        bass.notes.push_back(note(b * bar, 960, 38 + b, 100));
        kit.notes.push_back(note(b * bar, 120, 36, 110));
        kit.notes.push_back(note(b * bar + 480, 120, 38, 100));
    }
    lead.controls.push_back(ControlEvent{4 * bar, ControlType::ControlChange, 64, 127});
    bass.controls.push_back(ControlEvent{5 * bar + 240, ControlType::PitchBend, 0, 400});
    c.tracks = {lead, bass, kit};
    ChordEvent ch; ch.start = 4 * bar; ch.duration = 2 * bar; ch.symbol = "D"; ch.root = 2; ch.pitchClasses = {2, 6, 9};
    ChordEvent ch2; ch2.start = 6 * bar; ch2.duration = 2 * bar; ch2.symbol = "Bb/D"; ch2.root = 10; ch2.pitchClasses = {10, 2, 5}; ch2.bass = 2;
    c.chords = {ch, ch2};
    c.nextId = id + 200;
    return c;
}

}  // namespace mrtest
