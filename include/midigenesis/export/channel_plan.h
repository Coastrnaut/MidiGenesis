#pragma once
// MG-3582 channel allocation at export: gives every lane (track) of a song a port and a MIDI channel for a General MIDI
// export, without changing the song. Lanes share a channel only when that cannot change their sound: same instrument,
// the same controller, bend and pressure events, and no two notes of one key sounding at once. When the lanes need more
// ports (or files) than allowed, the plan is refused with the number needed; it never wraps channels silently.
// A lane's optional source route (Track::sourcePort/sourceChannel) can be replayed exactly for parity.
// Contract: specs/3582-mg-3582-channel-allocation-at-export/contracts/channel-plan.md.
// Pure C++20 (mg_core): no Qt, no network, no file access.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::exporter {

struct ChannelPlanOptions {
    int maxPorts = 1;                 // ports (or files) the export may use, >= 1
    bool replaySourceRoutes = false;  // lanes with a source route keep it exactly
};

struct LaneRoute {
    StableId lane = 0;        // the track's stable ID
    std::size_t index = 0;    // the track's position in the song
    int port = 0;             // 0-based
    int channel = 0;          // 0..15
    bool shared = false;      // joined a channel another lane already had
    bool replayed = false;    // placed from its source route
};

struct ChannelPlan {
    std::vector<LaneRoute> routes;    // one per track, in song order
    int ports = 1;                    // ports used (at least 1)
    std::vector<std::string> shares;  // "'a' and 'b' share port 1 channel 3", one per shared lane
};

// True when two lanes may sound on one channel without changing each other: same program, equal control lists and no
// overlapping notes of the same key (a note sounds from start to start + max(duration, 1)).
bool lanesCompatible(const Track& a, const Track& b);

// Errors: export.channels.invalid (a document channel outside 0..15, maxPorts < 1),
//         export.channels.needs_ports (the lanes need more ports than allowed).
Result<ChannelPlan> planChannels(const Composition& song, const ChannelPlanOptions& options = {});

// One song per port of the plan: only that port's tracks, in song order, with the planned channels. IDs, names,
// locks and everything else are unchanged. The plan must come from planChannels on the same song.
std::vector<Composition> portSongs(const Composition& song, const ChannelPlan& plan);

}  // namespace mg::exporter
