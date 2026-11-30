#pragma once
// MG-226 voice-leading optimization: voicing enumeration, a movement metric, an exact dynamic-programming
// optimiser with pins (locks) and six catalog strategies (vl_*). Pure C++20, deterministic; no Qt.
//
// Provenance: voice-leading parsimony and distance (Cohn 1998; Tymoczko 2011), dynamic programming (Bellman
// 1957), the assignment problem (Kuhn 1955) and four-part-writing / orchestration pedagogy (common tones,
// contrary outer voices, low-interval limits, spacing). Rules, penalties and thresholds are original choices.
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::voicelead {

using Voicing = std::vector<int>;  // strictly ascending MIDI pitches, lowest voice first

inline constexpr std::size_t kMaxVoicings = 4000;  // per chord; more fails with voicelead.too_large
inline constexpr int kMaxRegister = 36;             // wider registers are narrowed to the centred window
inline constexpr int kLowIntervalPitch = 52;        // low-interval limit applies below this pitch
inline constexpr int kLowIntervalMin = 7;           // minimum gap (semitones) above a voice below kLowIntervalPitch
inline constexpr int kFirstPool = 12;               // seeded first voicing among the best this many candidates

// Every valid voicing of a chord (FR-001), lexicographically ordered: `voices` distinct chord-tone pitches in
// [low, high] containing the root, min(voices, |pcs|) distinct pitch classes, upper adjacent gaps <= 12 and the
// lowest gap <= 19; rootInBass additionally requires the root pitch class in the lowest voice.
Result<std::vector<Voicing>> enumerateVoicings(const std::vector<int>& pcs, int root, int voices, int low, int high, bool rootInBass);

// Sum of |a_i - b_i| over voices lowest to highest; equals the minimum over all matchings of old to new voices.
int movement(const Voicing& a, const Voicing& b);
// Largest single-voice move |a_i - b_i|; the sorted matching also minimises this over all matchings.
int bottleneck(const Voicing& a, const Voicing& b);

struct Objective {
    std::function<bool(std::size_t chord, const Voicing&)> nodeOk = [](std::size_t, const Voicing&) { return true; };
    std::function<double(std::size_t chord, const Voicing&)> nodePenalty = [](std::size_t, const Voicing&) { return 0.0; };
    // chord is the index of `next`.
    std::function<bool(std::size_t chord, const Voicing& prev, const Voicing& next)> edgeOk = [](std::size_t, const Voicing&, const Voicing&) { return true; };
    std::function<double(std::size_t chord, const Voicing& prev, const Voicing& next)> edgePenalty = [](std::size_t, const Voicing&, const Voicing&) { return 0.0; };
};

// Node penalties + movement + edge penalties of a whole sequence (no rule checks).
double sequenceCost(const std::vector<Voicing>& seq, const Objective& o);

// Exact minimum-cost sequence over candidates[k] (chord k). `first` fixes chord 0; `pins` fix other chords and
// must be candidates satisfying nodeOk, otherwise voicelead.locked. Ties resolve to the lowest candidate index.
Result<std::vector<Voicing>> optimise(const std::vector<std::vector<Voicing>>& candidates, const Objective& o,
                                      const std::optional<Voicing>& first, const std::map<std::size_t, Voicing>& pins = {});

// Appends the six MG-226 strategies (vl_*). Called at the end of registerBuiltinStrategies.
void registerVoiceLeadingStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::voicelead
