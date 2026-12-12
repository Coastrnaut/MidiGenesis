#pragma once
// MG-1234: how much melodic material do the songs of an album share that nobody declared, and is it more than chance? A
// figure is one unit of the all-voice melodic fingerprint (diversity.h): six notes of one voice line described by four
// steps of interval and timing class, unchanged by transposition and tempo. Figures that match a declared motif are held
// out. Link rate = different figures of a song that also occur in another song / different figures, pooled over songs.
// Chance: the same rate after the steps of every voice line were put in random order. Similarity against chance, not a
// quality judgement and not a legal finding of copying. Read-only, seeded, deterministic, offline, Qt-free. Contract:
// specs/1234-mg-1234-album-cross-track-motif-link-rate-with-a-chance-baseline/contracts/album-links.md.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/analysis/diversity.h"
#include "midigenesis/core/json.h"

namespace mg::analysis {

inline constexpr const char* kAlbumLinksSchema = "mg.album.links/1";
inline constexpr std::size_t kMaxListedAlbumLinks = 100;

struct AlbumLinkOptions {
    int draws = 200;  // at least 1 is always made
    std::uint64_t seed = 20261212;
    bool topLineOnly = false;  // read only the highest line of each track; misses inner voices, for comparison
};

struct AlbumLinkSong {
    std::string song;
    bool measured = false;
    std::string reason;       // why it is not measured
    std::size_t figures = 0;  // different figures, held-out ones left out
    std::size_t heldOut = 0;  // different figures that match a declared motif
    std::size_t linked = 0;   // of `figures`, those found in another song
};

struct AlbumLinkMotif {
    std::string name;
    bool heldOut = false;  // false: too short to compare
};

struct AlbumLinkPlace {
    std::string song;
    int track = 0;  // index into Composition::tracks
    std::string trackName;
    std::string voice;  // voice line label of motif_search.h
    int bar = 0;        // 0-based
    Tick start = 0;
};

struct AlbumLink {
    FingerprintUnit steps;
    std::vector<AlbumLinkPlace> places;  // first occurrence per song, album order
};

struct AlbumLinkReport {
    AlbumLinkOptions options;
    bool measured = false;
    std::string reason;  // why nothing was measured
    std::vector<AlbumLinkSong> songs;
    std::vector<AlbumLinkMotif> motifs;
    std::size_t figures = 0;
    std::size_t linked = 0;
    // The numbers below are set when `measured`.
    double rate = 0.0;
    double chanceMean = 0.0;
    double chanceLow = 0.0;   // 2.5% point of the draws (nearest rank)
    double chanceHigh = 0.0;  // 97.5% point
    double chanceFiguresMean = 0.0;
    std::string verdict;  // above_chance | within_chance | below_chance
    std::size_t linkCount = 0;
    std::vector<AlbumLink> links;  // most songs first, then by steps; at most kMaxListedAlbumLinks
};

AlbumLinkReport albumLinks(const std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& motifs, const AlbumLinkOptions& options = {});
Json albumLinksJson(const AlbumLinkReport& report);

}  // namespace mg::analysis
