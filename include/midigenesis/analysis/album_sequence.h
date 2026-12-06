#pragma once
// MG-765 (R6-101): album sequencing with relation objectives and an exact permutation baseline.
//  - The objective of an order of the measured tracks is (violations, seam distance, input rank), compared
//    lexicographically, smaller is better. Violations = steps whose declared key or tempo relation fails on the notes
//    (MG-759 measurePair) + seam metrics outside their declared band (MG-759 measureSeam) + the order profile's score
//    when a profile is chosen (MG-695). Seam distance = sum of how far each banded seam metric with a value lies
//    outside its band, in band widths. The relation declared at step p applies to whichever tracks occupy positions
//    p and p+1 of a candidate order; pair and seam measurements are taken once per ordered pair and declaration.
//  - Up to `exactLimit` tracks every order is evaluated (method exhaustive); above, `samples` seeded orders
//    (RandomStream(seed).substream("album-sequence"), Fisher-Yates) plus the current order (method sampled).
//  - Percentile of an order = 100 x (orders with a worse (violations, seam distance) + half of the other orders with an
//    equal one) / orders; null when there are fewer than two orders. Positions among the album's own orders, never a
//    judgement of the music.
// Schema of the report: mg.album.sequence/1 (sorted keys, deterministic). Contract:
// specs/765-mg-765-album-sequencing-with-relation-objectives-and-ex/contracts/album-sequence.md.
// Part of mg_core: no Qt, no network, no file I/O.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kAlbumSequenceSchema = "mg.album.sequence/1";
inline constexpr std::uint64_t kAlbumSequenceSeed = 20261203;
inline constexpr const char* kAlbumSequenceStatement =
    "Positions among the album's own orders, not a judgement of the music.";

struct SeqTrack {
    std::string id;
    const Composition* song = nullptr;  // nullptr: no song version, not measured (excluded from the order)
    std::optional<double> energy;       // planned album energy (curves only)
};

// Profile score (lower is better) of an order given as indices into the measured tracks; nullopt: unknown profile.
using ProfileScorer = std::function<std::optional<std::size_t>(const std::vector<std::size_t>& order)>;

struct SeqOptions {
    std::uint64_t seed = kAlbumSequenceSeed;
    std::size_t samples = 100000;
    int exactLimit = 8;
    std::string planSource = "default";  // file | album | default (as given by the caller)
    std::string profile = "none";        // profile name for the report; the scorer does the scoring
};

struct SeqObjective {
    std::vector<std::string> order;    // track ids
    std::vector<std::size_t> indices;  // indices into the measured tracks
    std::size_t relation = 0, seam = 0, profile = 0;
    double seamDistance = 0.0;
    std::optional<double> percentile;
    std::size_t total() const { return relation + seam + profile; }
};

struct SeqCurvePoint {
    int position = 1;
    std::string track;
    std::optional<double> energy, tempo, density, registerMean;
};

struct SeqReport {
    std::string method = "none";  // exhaustive | sampled | none
    std::size_t orders = 0;
    std::optional<std::uint64_t> seed;  // sampled only
    std::string profile = "none";
    std::string planSource = "default";
    std::string planReason;  // why the default plan replaced the given one ("" otherwise)
    SeqObjective chosen, current;
    std::map<std::size_t, std::size_t> distribution;  // violations total -> orders
    std::vector<SeqCurvePoint> curves;
    std::vector<std::string> notMeasured;
    bool nothingToOrder = false;  // fewer than two measured tracks
};

// Errors: ws.album.relations.* from validateRelationPlan(plan); ws.album.order_profile when the scorer returns nullopt.
Result<SeqReport> albumSequence(const std::vector<SeqTrack>& tracks, const album::RelationPlan& plan,
                                const ProfileScorer* profile, const SeqOptions& options = {});
Json albumSequenceJson(const SeqReport& r);

}  // namespace mg::analysis
