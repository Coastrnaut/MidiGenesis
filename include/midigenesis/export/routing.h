#pragma once
// MG-2205 role-to-instrument routing dictionary: one entry per track role naming the DAW instrument, the MIDI channel
// and the program. `midigenesis export FILE --out OUT.mid --routing R.json` writes it from the song when R.json does not
// exist and uses it (an existing file is only read, never rewritten); every track of a role then gets the entry's
// channel and program. Without a dictionary nothing here runs, so exports keep their bytes.
// Contract: specs/2205-mg-2205-rs-002-residual-no-role-to-instrument-routing-dictionary-in/contracts/routing-cli.md.
// Pure C++20 (mg_core): no Qt, no network, no file access.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/channel_plan.h"

namespace mg::exporter {

inline constexpr const char* kRoutingSchema = "mg.routing";
inline constexpr std::size_t kRoutingMaxBytes = 256u * 1024u;

struct RoutingEntry {
    TrackRole role = TrackRole::Other;
    std::string instrument;  // 1..80 characters, no control characters
    int channel = 1;         // 1..16, as DAWs show it
    int program = 1;         // 1..128, as DAWs show it
};

struct RoutingDictionary {
    std::vector<RoutingEntry> routes;  // unique roles
};

struct RoutingChange {
    std::size_t track = 0;  // position in the song
    TrackRole role = TrackRole::Other;
    int fromChannel = 0, toChannel = 0;  // 1-based
    int fromProgram = 0, toProgram = 0;  // 1-based
};

struct RoutedSong {
    Composition song;                    // a copy with the dictionary's channel and program on every track
    std::vector<RoutingChange> changes;  // tracks whose channel or program changed, song order
};

// One entry per role in order of the role's first track: that track's channel and program; the instrument is the General
// MIDI program name, "Drum kit" for drums and percussion.
RoutingDictionary routingFromSong(const Composition& song);
// {"routes":[{"channel","instrument","program","role"}...],"schema":"mg.routing","version":1}
Json routingToJson(const RoutingDictionary& d);
// Errors export.routing.invalid: over kRoutingMaxBytes, not JSON, wrong schema or version, unknown key, unknown or
// duplicate role, a channel outside 1..16, a program outside 1..128, an empty, long or control-character instrument.
Result<RoutingDictionary> routingFromText(std::string_view text);
// Error export.routing.missing_role when a role of the song has no entry (entries for other roles are ignored).
Result<RoutedSong> applyRouting(const Composition& song, const RoutingDictionary& d);
// "'<name>' (track <i>) planned on channel <c>, routing says <d>" for every lane the channel plan moved off its
// dictionary channel (1-based); empty when every lane kept it.
std::vector<std::string> routingMoves(const Composition& routed, const ChannelPlan& plan);

}  // namespace mg::exporter
