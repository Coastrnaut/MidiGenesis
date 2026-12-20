#pragma once
// MG-2045: shared motifs. A 4-note figure is shared between two or more parts only when every part plays it with the
// same rhythm (onset offsets and durations in ticks) AND the same interval sequence, so a transposed copy counts and a
// rhythm-only match does not (research ruling g019, 2026-12-19). The list is shown by MCP `score.motifs` and by
// `studio melody motifs --json` under `shared`; no catalogue metric reads it. Read-only, deterministic, Qt-free.
// Contract: specs/2045-mg-2045-evaluation-melody-and-motif-system-guard/contracts/shared-motifs.md.
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr std::size_t kMaxSharedMotifs = 64;

struct SharedMotifPlace {
    int track = 0;           // index in the score
    Tick start = 0;          // tick of the part's first place
    int firstPitch = 0;
    int transposition = 0;   // firstPitch minus the first listed part's firstPitch
};

struct SharedMotif {
    std::vector<Tick> offsets;    // 4, ticks from the window's first onset (first 0)
    std::vector<Tick> durations;  // 4
    std::vector<int> intervals;   // 3, semitones between consecutive notes
    std::vector<SharedMotifPlace> parts;  // at least 2, track order
};

struct SharedMotifs {
    std::vector<SharedMotif> entries;  // earliest start first, ties by offsets, durations, intervals; at most 64
    bool truncated = false;
};

struct SharedMotifOptions {
    // true (the product setting): the interval sequence is part of the match. false exists only for the planted test
    // that shows a rhythm-only pair would be listed without it.
    bool requirePitchMatch = true;
};

SharedMotifs findSharedMotifs(const Composition& c, SharedMotifOptions options = {});
// JSON array of entries {offsets, durations, intervals, parts [{track, start, first_pitch, transposition}]}.
Json sharedMotifsJson(const SharedMotifs& s);

}  // namespace mg::analysis
