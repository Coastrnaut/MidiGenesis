#pragma once
// MG-3335 (full-review group DRAFT-04b): two Standard MIDI Files compared in layers, so a change that only a score reader
// sees is kept apart from a change a performer hears (studio smf diff --what layers).
//   metadata (seen): track names and their order, plain text, copyright, instrument names, sequencer-specific and every
//                    other meta type (sequence number, channel prefix, port, SMPTE offset)
//   notation (seen): markers, cue points, lyrics, key and time signatures, MidiGenesis texts (every text starting "mg:")
//   notes (heard):   (channel, pitch, start, length, velocity) on any track; the same channel, pitch and start with another
//                    length or velocity is "changed", every other difference one "lost" and/or one "added"; a note that
//                    never ends has the length null
//   timing (heard):  tempo
//   programs (heard): program change, bank select (controllers 0 and 32)
//   controllers (heard): every other controller, pitch bend, key and channel pressure, SysEx
// Events are compared as multisets whatever track holds them, so a track reorder or a format 0/1 re-encoding alone changes
// nothing heard; track names are compared as the track-name texts in file order. Ticks are compared as exact fractions and
// shown in A's PPQ (exact false when B's start or length does not scale exactly). The order within one tick counts where, on one
// channel, a value in force at a note or after the tick differs, or a key ends before instead of after it starts (FR-004b). Qt-free, no files, no network, no file times. Contract:
// specs/3335-mg-3335-full-review-group-draft-04b/contracts/smf-layers.md.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf_doc.h"

namespace mg::midi::doc {

inline constexpr const char* kSmfLayersSchema = "mg.smf.layers/1";
inline constexpr std::array<const char*, 6> kSmfLayerNames = {"metadata", "notation", "notes", "timing", "programs", "controllers"};

struct LayerChange {
    std::string layer;  // one of kSmfLayerNames
    std::string kind;   // added | lost | changed
    std::string track;  // the track name (UTF-8); "" for a file-scope change
    int channel = -1;   // 0-15, or -1 for meta events, SysEx and file-scope changes
    std::int64_t tick = 0;
    int bar = 0, beat = 0;  // from 1 in A's metre; 0 and 0 for the scope `file` (track names and order)
    std::int64_t offset = 0;
    bool exact = true;
    Json a, b;  // the event values in A and B, null when absent
};
struct LayerSummary {
    bool heard = false;
    std::vector<LayerChange> changes;  // ordered by tick, track, channel, kind
};
struct LayerPlace {
    int channel = 0;  // -1: SysEx
    std::int64_t tick = 0;  // A's PPQ
    int bar = 0, beat = 0;
    std::int64_t offset = 0;
};
// What `identical` does not cover (FR-005). note_off_order: note-offs among themselves, and against a note-on of another pitch, which
// can be heard on a sound that plays one voice (mono).
inline constexpr std::array<const char*, 6> kSmfNotCompared = {"release_velocity",   "end_of_track",   "time_signature_clocks",
                                                               "unmatched_note_off", "note_off_order", "sysex_order_between_tracks"};
struct LayerReport {
    std::string layerOutcome;  // identical | metadata_only | structure_only | order_unknown | sounding
    bool bytesIdentical = false;
    std::array<LayerSummary, 6> layers;  // in the order of kSmfLayerNames
    // Places where one channel is used by two tracks at one tick, so no order is defined, and the two files differ; and places where
    // SysEx stands in another order (channel -1). One entry is enough that the outcome is not identical.
    std::vector<LayerPlace> orderUnknown;
    const LayerSummary& layer(const std::string& name) const;
};

// The layer report of A against B. `bytesIdentical` is the caller's comparison of the two files' bytes.
LayerReport layers(const Doc& a, const Doc& b, bool bytesIdentical);
// {schema, layer_outcome, bytes_identical, layers: {<name>: {heard, count, changes: [...]}}, order_unknown, not_compared}.
Json layersJson(const LayerReport& r);

}  // namespace mg::midi::doc
