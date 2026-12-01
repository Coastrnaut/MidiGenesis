#pragma once
// Studio 2.0 global transport readout (MG-396). Qt-free. The shell header shows one transport for every workspace:
// play state, position (bar.beat.tick), loop range, and the tempo, key and meter of the song at the playhead. The
// readout is derived from the song and the single transport's snapshot; it owns nothing and changes nothing.
#include <cstdint>
#include <optional>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/core/transport.h"

namespace mg::shell {

struct TransportReadout {
    std::string state;     // "Stopped", "Playing", "Paused"
    std::string owner;     // "song", "instrument preview", "candidate audition", "nothing loaded"
    std::string position;  // "bar.beat.tick", 1-based bar and beat, e.g. "3.2.0"
    Tick tick = 0;         // playhead tick in the song
    std::string tempo;     // e.g. "120 BPM" (two decimals only when fractional, e.g. "97.50 BPM")
    std::string key;       // e.g. "D minor" (key change in force at the playhead's bar)
    std::string meter;     // e.g. "6/8"
    std::string loop;      // "Loop off" or "Loop 2.1.0 - 4.1.0"
    bool stale = false;    // the loaded song audio no longer matches the song (an edit happened)
    std::string text() const;  // one line for the header and its accessible description
};

// Song position: the playhead in seconds (from the transport snapshot) mapped through the song's tempo map; clamped
// to 0 for negative input. Loop bounds are mapped the same way when active.
TransportReadout transportReadout(const Composition& song, const transport::TransportSnapshot& snap);

// The key in force at a 0-based bar (initial key, then the last key change whose bar <= bar).
KeySignature keyAtBar(const Composition& song, int bar);
std::string keyName(const KeySignature& k);  // "C major", "F# dorian" (sharps), "Bb minor" (flat keys spelled flat)

// Loop range for the "Loop" command: the selected bar range when one is given (begin < end), else the whole song
// (bar 0 to the end of the last bar holding a note or section). Returned in seconds of the song's tempo map.
// Errors: shell.transport.empty_song (nothing to loop).
struct LoopSeconds {
    double start = 0.0, end = 0.0;
};
Result<LoopSeconds> loopRange(const Composition& song, std::optional<std::pair<Tick, Tick>> selection);

}  // namespace mg::shell
