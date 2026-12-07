#pragma once
// MG-920/MG-921 (Round 7 G4): a byte-level Standard MIDI File view with the exact semantics of the experiment
// pipeline's scripts/experiments/smf.py (read, notes, metre_map), so the analysis outputs that replace Python
// (`studio analyze form-score`, `studio lab seam-table`) read a realised SMF the way the old scripts did:
//  - chunks that are not MTrk are skipped, at most the header's track count is read;
//  - running status is kept across every event kind (also after meta and sysex events, as smf.py does);
//  - note on with velocity 0 and note off are both "off"; a note pairs its first open on of the same (channel, pitch)
//    (first in, first out); unmatched ons and offs are dropped;
//  - notes are sorted as Python tuples (track, onset, pitch, duration, velocity, channel);
//  - the metre map is the sorted set of (tick, numerator, 2^denominator power).
// This is not the product SMF importer (midigenesis/midi/smf.h): it never builds a Composition. Read-only, Qt-free.
#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::analysis::smfview {

struct SmfNote {
    int track = 0;
    long long onset = 0;
    int pitch = 0;
    long long duration = 0;
    int velocity = 0;
    int channel = 0;
    auto key() const { return std::tie(track, onset, pitch, duration, velocity, channel); }
    bool operator<(const SmfNote& o) const { return key() < o.key(); }
    bool operator==(const SmfNote& o) const { return key() == o.key(); }
};

struct Metre {
    long long tick = 0;
    int numerator = 4;
    long long denominator = 4;
    auto key() const { return std::tie(tick, numerator, denominator); }
    bool operator<(const Metre& o) const { return key() < o.key(); }
    bool operator==(const Metre& o) const { return key() == o.key(); }
};

struct SmfView {
    int format = 0;
    int ppq = 0;
    std::vector<SmfNote> notes;   // smf.notes(song)
    std::vector<Metre> metres;    // smf.metre_map(song)
};

// Error smf.not_smf (no MThd), smf.truncated (an event runs past its chunk).
Result<SmfView> readSmf(const std::string& bytes);

// smf.py's bar length from the first metre (4/4 when none): ppq * 4 * num // den.
long long barTicks(const SmfView& v);

// (start, length) of the bar holding `tick` under the metre map (4/4 when none), as e17 bar_of does.
std::pair<long long, long long> barOf(long long tick, int ppq, const std::vector<Metre>& metres);

}  // namespace mg::analysis::smfview
