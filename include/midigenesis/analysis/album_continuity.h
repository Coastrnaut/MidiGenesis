// MG-1880 (CAP-0354): continuity of the album order against the MG-765 sequence permutation baseline.
// For each of the nine MG-759 join measures (album::albumSeamFieldIds, read under the all-free join, values only) the
// album order's value is the mean over its adjacent joins with a value; its percentile is its position among the
// control orders: every order of the measured tracks up to exactLimit (exhaustive; the album order is one of them and
// only the other orders count as ties), else `samples` orders shuffled from RandomStream(seed).substream("album-sequence")
// as the sequence draws them (sampled). Percentile = 100 x (controls lower + half of the other controls equal) /
// controls with a value, null below two such controls or for an unknown album value. Descriptive only: a position
// among the album's own orders, never a quality judgement; the album is not changed. Qt-free, offline, deterministic.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_sequence.h"
#include "midigenesis/core/json.h"

namespace mg::analysis {

inline constexpr const char* kAlbumContinuitySchema = "mg.album.continuity/1";
inline constexpr const char* kAlbumContinuityStatement =
    "Positions among the album's own orders (descriptive), not a judgement of the music.";

struct ContinuityRow {
    std::string metric;
    std::optional<double> value;       // mean over the album order's joins with a value
    std::size_t joins = 0;             // joins of the album order with a value
    std::optional<double> percentile;  // null: fewer than two controls with a value, or no album value
    std::size_t controls = 0;          // controls with a value
};

struct ContinuityReport {
    std::string method = "none";  // exhaustive | sampled | none
    std::size_t orders = 0;
    std::optional<std::uint64_t> seed;
    std::vector<std::string> order;  // album order of the measured track ids
    std::vector<ContinuityRow> rows;  // albumSeamFieldIds() order
    std::vector<std::string> notMeasured;
};

// Pair values of one metric: cell i * n + j for the join from measured track i to j (nullopt: no value).
using ContinuityPairValues = std::vector<std::optional<double>>;

// The mean value of one order (indices into the measured tracks) over its joins with a value; nullopt when none.
std::optional<double> continuityOrderValue(const ContinuityPairValues& pairs, std::size_t n, const std::vector<std::size_t>& order);

// Controls exactly as albumSequence walks them (options.seed, samples, exactLimit; profile and plan ignored).
ContinuityReport albumContinuity(const std::vector<SeqTrack>& tracks, const SeqOptions& options);
Json albumContinuityJson(const ContinuityReport& r);

}  // namespace mg::analysis
