#pragma once
// MG-3004: details of the motif report (`studio melody motifs`): a playable bar range, section and pickup reading for
// every place, the transposed and rhythm-changed relatives of each motif, a static flag, and a motif read from a start the
// person chooses. The figures counted as motifs and ostinatos stay those of MG-1648; no metric reads any of this.
// Contract: specs/3004-mg-3004-cap-evaluation-metrics-motif-details-eng/contracts/motif-details.md.
// Read-only, deterministic, offline, Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/motif_discovery.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr int kMotifRelativesCap = 64;  // lead ruling 2026-12-24 (research R161)

struct MotifOccurrence {
    std::string kind;  // place, transposed or rhythm_changed
    Tick start = 0, end = 0;
    std::vector<StableId> noteIds;
    int firstBar = 1, lastBar = 1;  // 1-based
    std::string loopBars;           // "A-B", as `render --loop-bars` takes it
    std::string section;            // label of the section holding the first note; empty (JSON null) without one
    bool pickup = false;
    int downbeatBar = 0;            // with pickup
    int semitones = 0;              // transposed
    int changedOnsets = 0, changedLengths = 0;  // rhythm_changed
};

struct MotifDetail {
    std::vector<MotifOccurrence> places;     // the literal places, in the order of MotifDiscovery
    std::vector<MotifOccurrence> relatives;  // by start, at most kMotifRelativesCap
    bool relativesTruncated = false;
    bool staticPitch = false;
};

struct OstinatoDetail {
    bool staticPitch = false;
    int firstBar = 1, lastBar = 1;
    std::string loopBars;
};

struct ChosenStart {
    int track = -1;
    Tick start = 0;
    int notes = 4;
    std::string text = {};  // the BAR:BEAT given; empty: written from `start`
};

struct ChosenMotif {
    int track = -1;
    Tick start = 0;
    std::string startText;  // BAR:BEAT, the text given
    std::vector<int> pitches;
    MotifDetail detail;
};

struct MotifDetails {
    std::vector<MotifDetail> motifs;        // one per MotifDiscovery::motifs entry
    std::vector<OstinatoDetail> ostinatos;  // one per MotifDiscovery::ostinatos entry
    std::optional<ChosenMotif> chosen;
};

// "BAR:BEAT" (from 1; beats in the metre's beat, in halves) to a tick. Errors: studio.usage.params.
Result<Tick> parseMotifStart(const Composition& c, const std::string& text);
// Errors (chosen start only): studio.usage.params (notes outside 4..8), studio.usage.start (no note starts there,
// named as BAR:BEAT; fewer notes left than asked, with the count left).
Result<MotifDetails> motifDetails(const Composition& c, const MotifDiscovery& d, const std::optional<ChosenStart>& chosen = std::nullopt);
// Adds the detail keys to the MG-1648 JSON (motifDiscoveryJson); every existing key keeps its value.
void addMotifDetailsJson(const Composition& c, const MotifDetails& details, Json& report);

}  // namespace mg::analysis
