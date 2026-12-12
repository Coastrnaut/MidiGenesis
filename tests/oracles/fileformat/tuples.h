// Note-tuple layer of the independent SMF oracle (MG-1037, fold S-1 of the Round 8 research hand-off, section 2).
// Standard C++20 only; it reads the oracle's own parsed events (smf.h) and never the product reader (independence rule,
// governance.oracle_independence). Rules: a note-on with velocity 0 is a note-off; same channel and key pair first in,
// first out; an open note ends at its track's end-of-track tick with flag unclosed_note; ticks become 480 PPQ by exact
// integer arithmetic (t * 480 / division) and a remainder is flag ppq_not_integral, never a rounding; the channel is
// not part of the tuple; the track id is the first track-name text and the index is recorded beside it.
#pragma once

#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

#include "smf.h"

namespace oracle {

// One paired note in source ticks (reporting mode).
struct PairedNote {
    std::int64_t on = 0;
    std::int64_t off = 0;
    int ch = 0;
    int key = 0;
    int vel = 0;
    bool closedAtEnd = false;  // no note-off before end of track
};

struct Flag {
    std::string name;   // ppq_not_integral | unclosed_note | unmatched_off | track_id_ambiguous
    int track = -1;     // track index (first listed track for track_id_ambiguous)
    std::int64_t tick = -1;
    int key = -1;
    int division = -1;
    std::string reason;          // track_id_ambiguous: missing | duplicate
    std::vector<int> tracks;     // track_id_ambiguous: all affected indexes
    int ch = -1;                 // MG-1148: channel of an unmatched_off or unclosed_note flag (not printed)
};

struct PairReport {
    std::vector<PairedNote> notes;
    std::vector<Flag> flags;  // unmatched_off and unclosed_note
};

// Reporting pairing over one track's events; never throws for a missing or an unmatched note-off.
PairReport pairNotes(const std::vector<Event>& events, int trackIndex);

struct NoteTuple {
    std::string track;   // first FF 03 text of the track ("" when missing)
    int index = 0;       // MTrk index, recorded, never the key
    int program = -1;    // first program change of the track; -1 prints "none"
    int pitch = 0;
    std::int64_t onset = 0;     // at 480 PPQ
    std::int64_t duration = 0;  // at 480 PPQ
    int velocity = 0;
};

struct TupleReport {
    std::vector<NoteTuple> tuples;
    std::vector<Flag> flags;
    std::vector<std::pair<std::int64_t, std::int64_t>> tempo;      // (tick at 480, us per quarter)
    std::vector<std::tuple<std::int64_t, int, int>> meter;          // (tick at 480, numerator, denominator)
};

TupleReport readTuples(const SmfFile& f);

// Region membership by onset only, half-open [start, end).
bool inRegion(std::int64_t onset, std::int64_t start, std::int64_t end);

// MG-1039: bar starts of a file from its own track-0 tempo and meter maps, at the file's division. One line per bar
// "bar N tick T us U" (bars 1-based, while T is before the file end), then "end tick E us U"; U = microseconds from
// tick 0 rounded to nearest (sum of ticks x us per quarter / division); the file end is the latest end-of-track tick.
std::string barsText(const SmfFile& f);

// Canonical JSON (contracts/oracle-smf-cli.md of MG-1037): fixed key order, one tuple or flag per line.
std::string tuplesJson(const TupleReport& r);

}  // namespace oracle
