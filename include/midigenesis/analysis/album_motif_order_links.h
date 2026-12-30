#pragma once
// MG-1415: adjacent-pair motif links of an album order and of one seeded shuffled order (mg.album.motif_order_links/1),
// read from an MG-703 album motif map. A pair of adjacent songs is linked for a motif when both songs are measured and
// carry a whole use (type not fragmented) of it. A motif that was not searched has its status and no pairs.
// The shuffled order is the first of at most kOrderLinkDraws seeded Fisher-Yates permutations of the track positions that
// differs from the album order; with one track there is none.
// Descriptions, not quality judgements; never applied to the album. Contract:
// specs/1415-mg-1415-album-musician-create-cap-0113-part-3/contracts/album-motif-order-links.md. Qt-free, offline,
// deterministic for a seed.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/core/json.h"

namespace mg::analysis {

inline constexpr const char* kAlbumMotifOrderLinksSchema = "mg.album.motif_order_links/1";
inline constexpr std::uint64_t kOrderLinksSeed = 20261203;
inline constexpr int kOrderLinkDraws = 1000;
inline constexpr const char* kNoOtherOrderNote = "no other order (one track)";

struct OrderLinkPair {
    std::string from, to;
    bool linked = false;
};
struct OrderLinks {
    std::vector<OrderLinkPair> pairs;
    std::size_t linked = 0;
};
struct MotifOrderLinks {
    std::string name, status;  // searched | not_searchable
    OrderLinks album;
    std::optional<OrderLinks> shuffled;
};
struct AlbumMotifOrderLinks {
    std::uint64_t seed = kOrderLinksSeed;
    std::vector<std::string> albumOrder;
    std::optional<std::vector<std::string>> shuffledOrder;
    std::vector<MotifOrderLinks> motifs;
};

// The first seeded permutation of 0..n-1 that is not the identity (nullopt when n < 2).
std::optional<std::vector<std::size_t>> shuffledPositions(std::size_t n, std::uint64_t seed);
AlbumMotifOrderLinks albumMotifOrderLinks(const AlbumMotifMap& map, std::uint64_t seed = kOrderLinksSeed);
Json albumMotifOrderLinksJson(const AlbumMotifOrderLinks& links);

}  // namespace mg::analysis
