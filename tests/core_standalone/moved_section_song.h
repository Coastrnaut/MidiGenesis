#pragma once
// MG-4967: a song of 16 bars with the sections A, B, C and D over the same four chords, each with its own lead. An assistant's part is a new
// bass in bars 9-12, made for C. Qt-free.
#include <algorithm>
#include <string>

#include "midigenesis/core/score.h"

namespace moved_song {

using namespace mg;

inline void addLeadBar(Composition& c, int bar0, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = c.timeMap.barToTick(bar0);
    n.duration = 960;
    n.pitch = pitch;
    c.tracks[0].notes.push_back(n);
}
inline Composition song(bool sections = true) {
    Composition c;
    c.title = "Four sections";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    c.tracks.push_back(lead);
    const int roots[] = {0, 5, 7, 0};
    const char* symbols[] = {"C", "F", "G", "C"};
    for (int bar = 0; bar < 16; ++bar) {
        ChordEvent e;
        e.start = c.timeMap.barToTick(bar);
        e.duration = c.timeMap.barToTick(bar + 1) - e.start;
        e.symbol = symbols[bar % 4];
        e.root = roots[bar % 4];
        e.pitchClasses = {e.root, (e.root + 4) % 12, (e.root + 7) % 12};
        c.chords.push_back(e);
        addLeadBar(c, bar, 72 + e.root % 12 + (bar / 4 == 1 ? 4 : bar / 4 == 2 ? 7 : bar / 4 == 3 ? 12 : 0));
    }
    if (sections)
        for (int i = 0; i < 4; ++i) c.sections.push_back(Section{std::string(1, static_cast<char>('A' + i)), "verse", i * 4, 4, 0.5, 0.5, false});
    return c;
}
// The part: a new bass on the roots of bars 9-12.
inline void addBass(Composition& c) {
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    for (int bar = 8; bar < 12; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = c.timeMap.barToTick(bar);
        n.duration = 960;
        n.pitch = 36 + c.chords[static_cast<std::size_t>(bar)].root;
        bass.notes.push_back(n);
    }
    c.tracks.push_back(bass);
}
// Two groups of four bars change places, with their lead; `sections` counts from 0.
inline void swapSections(Composition& c, int first, int second) {
    const auto moved = [&](int bar) { return bar / 4 == first ? bar + (second - first) * 4 : bar / 4 == second ? bar + (first - second) * 4 : bar; };
    for (Note& n : c.tracks[0].notes) n.start = c.timeMap.barToTick(moved(c.timeMap.tickToBar(n.start).bar));
    std::sort(c.tracks[0].notes.begin(), c.tracks[0].notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    if (c.sections.empty()) return;
    std::swap(c.sections[static_cast<std::size_t>(first)], c.sections[static_cast<std::size_t>(second)]);
    for (std::size_t i = 0; i < c.sections.size(); ++i) c.sections[i].startBar = static_cast<int>(i) * 4;
}

inline const std::string kSwapped = "sections bars 9-12: was C, is B";
inline const std::string kSwappedMusic = "the music of bars 9-12 stands in bars 5-8 now";

}  // namespace moved_song
