#pragma once
// MG-1648: motif discovery on the notes alone. A figure is 4 to 8 consecutive notes of a part's melody line (the highest
// note at each start); two places hold the same figure only when pitches, onset offsets and durations are all equal (a
// literal repeat). Back-to-back runs of three or more places are ostinatos and are never motifs; a figure with two or more
// places outside every ostinato run is a motif, tagged or not. The longest figure wins; notes already counted are not
// counted again. A description of the notes, not a judgement. Read-only, deterministic, Qt-free.
// Contract: specs/1648-mg-1648-studio-song-cli-musician-measure/contracts/melody-motifs.md.
#include <optional>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kMelodyMotifsSchema = "mg.studio.melody_motifs/1";
inline constexpr int kMotifMinNotes = 4;
inline constexpr int kMotifMaxNotes = 8;
inline constexpr int kOstinatoMinRun = 3;

struct MotifPlace {
    Tick start = 0;
    Tick end = 0;  // end of the last note
    std::vector<StableId> noteIds;
    bool tagged = false;  // every note carries a motif tag
};

struct DiscoveredMotif {
    int track = -1;
    std::vector<int> pitches;
    std::vector<MotifPlace> places;  // two or more
    bool tagged = false;             // any place tagged
};

struct DiscoveredOstinato {
    int track = -1;
    std::vector<int> pitches;
    int run = 0;  // back-to-back places, at least kOstinatoMinRun
    Tick start = 0;
    Tick end = 0;
    bool tagged = false;
};

struct MotifDiscovery {
    std::vector<int> tracks;  // the parts searched
    std::vector<DiscoveredMotif> motifs;
    std::vector<DiscoveredOstinato> ostinatos;
};

// Every pitched part that is not drums or percussion, or only `track` (which must be such a part; error melody.track).
Result<MotifDiscovery> discoverMotifs(const Composition& c, std::optional<int> track = std::nullopt);
Json motifDiscoveryJson(const Composition& c, const MotifDiscovery& d);

}  // namespace mg::analysis
