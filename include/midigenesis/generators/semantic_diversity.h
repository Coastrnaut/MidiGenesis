#pragma once
// MG-253 order-aware semantic descriptor of a strategy output and set distances (Qt-free). One event per onset:
// sounding pitch-class set relative to the key tonic, metric position (16ths in the bar), micro-timing (sixths of
// a 16th), accent (top-note velocity vs the median: ghost <= -12, normal, accent >= +12), duration (16ths, cap 16), inter-onset interval to the next onset (16ths, cap
// 32) and top-line interval from the previous onset (clamped to +-12). The descriptor is the set of hashed
// shingles of 3 consecutive events (fewer when the output has fewer events). Distance = 1 - Jaccard similarity.
// Intra-set (seeds) and inter-set (strategies) distances follow Yang & Lerch 2020 (register S032). A structural
// similarity measurement of note data, never a perceptual or quality judgement.
#include <cstddef>
#include <cstdint>
#include <vector>

#include "midigenesis/generators/generators.h"

namespace mg::gen {

inline constexpr int kDiversitySeeds = 8;                  // seeds 1..8
inline constexpr double kSemanticMergeDistance = 0.10;     // seeds closer than this form one semantic class
inline constexpr int kOpenMinClasses = 4;                  // open seed policy: classes among the 8 seeds
inline constexpr double kOpenMinMeanDistance = 0.25;       // open seed policy: mean pairwise seed distance
inline constexpr double kNearDuplicateDistance = 0.20;     // strategies closer than this are near-duplicates
inline constexpr double kReviewDistance = 0.40;            // MG-2142: closer pairs are listed for review (no failure by itself)

struct SemanticDescriptor {
    std::vector<std::uint64_t> shingles;  // sorted, unique
    std::size_t events = 0;               // onsets
};

SemanticDescriptor semanticDescriptor(const std::vector<Note>& notes, const Context& ctx);
// MG-2400: which earlier note the top-line interval token is measured from. EventStream is the MG-253 descriptor above
// (the previous onset's top note). WithinVoice measures from the previous note of the top note's own voice: notes are
// taken by onset (ties by pitch, highest first) and each joins the open voice whose last pitch is nearest, when that is at
// most 7 semitones and the voice has no note at this onset (ties to the voice started first); otherwise it starts a new
// voice (interval 0). Only the interval token differs. Enforcement keeps EventStream (MG-2400 FR-003).
enum class IntervalReference { EventStream, WithinVoice };
SemanticDescriptor semanticDescriptor(const std::vector<Note>& notes, const Context& ctx, IntervalReference reference);
// MG-2400: the per-onset interval tokens (-12..12) of the descriptor with this reference, in onset order.
std::vector<int> semanticIntervals(const std::vector<Note>& notes, const Context& ctx, IntervalReference reference);
// 1 - |A n B| / |A u B|; 0 when both are empty.
double semanticDistance(const SemanticDescriptor& a, const SemanticDescriptor& b);
// Symmetric mean nearest-neighbour distance between two sets of descriptors (each element's minimum distance to
// the other set, averaged over both directions); 1 when either set is empty.
double seedSetDistance(const std::vector<SemanticDescriptor>& a, const std::vector<SemanticDescriptor>& b);
// Number of single-linkage classes with members closer than mergeBelow.
int semanticClasses(const std::vector<SemanticDescriptor>& descriptors, double mergeBelow = kSemanticMergeDistance);

}  // namespace mg::gen
