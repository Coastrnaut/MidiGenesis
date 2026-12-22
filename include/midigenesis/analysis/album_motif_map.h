#pragma once
// MG-703 (R6-099): album motif map with chance baseline. For every bible motif and every song of an album: every
// occurrence in every voice of every pitched track (MG-687 searchMotifAllVoices, which runs the MG-680 development
// detector per voice line), in three forms - prime, inverted (pitches mirrored around the first pitch) and retrograde
// (notes reversed in time) - each a query of the same detector, never a matcher of its own. Each coverage figure stands
// beside a chance baseline: per song, 1,000 interval patterns of the motif's length drawn from the song's own interval
// distribution (seeded), searched the same way; per motif, a 95% Poisson-binomial band over the per-song chance rates.
// A whole-motif use is any occurrence whose type is not "fragmented". Measurements against chance, never quality
// judgements. Inputs are compositions and note lists (no composer types). Contract:
// specs/703-mg-703-album-motif-map-with-chance-baseline/contracts/album-motif-map.md. Qt-free, offline, deterministic.
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kAlbumMotifMapSchema = "mg.album.motif_map/1";
inline constexpr int kAlbumMotifMinNotes = 3;

struct AlbumMotifInput {
    std::string name;
    std::vector<Note> notes;  // pitched notes in time order (ticks at the songs' ppq)
};

struct AlbumSongInput {
    std::string id;                      // album track id
    const Composition* song = nullptr;   // nullptr: no song version (not_measured)
};

struct AlbumMotifOptions {
    int chanceDraws = 1000;
    std::uint64_t seed = 20261203;
    double band = 0.95;        // band upper end: smallest count c with P(X <= c) >= band
    double songChance = 0.05;  // found_above_chance when the song's chance rate is at most this
};

enum class MotifForm { Prime, Inverted, Retrograde };
const char* motifFormName(MotifForm f);  // prime | inverted | retrograde

struct AlbumMotifOccurrence {
    std::string track;
    int trackIndex = 0;
    std::string voice;
    int voiceOrder = 0;
    std::optional<std::string> section;
    int bar = 1, beat = 1, barLast = 1;
    MotifForm form = MotifForm::Prime;
    std::string type;  // development detector type
    int semitones = 0;
    Tick startTick = 0, endTick = 0;
};

struct AlbumMotifCell {
    std::string song;
    bool measured = false;
    std::size_t wholeUses = 0, fragments = 0;
    std::array<std::size_t, 3> byForm{};
    std::map<std::string, std::size_t> byType;
    std::optional<double> chanceRate;  // null: no interval pool
    std::optional<double> chanceMean;
    bool found = false;
    bool foundAboveChance = false;
    std::vector<AlbumMotifOccurrence> occurrences;
};

struct AlbumMotifCoverage {
    std::size_t songsSearched = 0;    // measured songs with a chance rate
    std::size_t songsWithUse = 0;     // among songsSearched
    double expectedCount = 0.0;
    std::size_t bandUpperCount = 0;
    std::string verdict;              // above_chance | within_chance | "" (reason given)
    std::string reason;
};

struct AlbumMotifResult {
    std::string name;
    int notes = 0;
    std::string status;  // searched | not_searchable
    AlbumMotifCoverage coverage;
    std::vector<AlbumMotifCell> cells;  // album order
};

struct AlbumMotifMap {
    AlbumMotifOptions options;
    std::vector<AlbumSongInput> songs;
    std::vector<AlbumMotifResult> motifs;
};

// Errors: development.* from the detector (other than a too-short motif, which is reported not_searchable).
Result<AlbumMotifMap> albumMotifMap(const std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& motifs,
                                    const AlbumMotifOptions& options = {});
Json albumMotifMapJson(const AlbumMotifMap& m);

// Upper end of the band: the smallest c with P(X <= c) >= level for X ~ Poisson-binomial(rates).
std::size_t poissonBinomialUpper(const std::vector<double>& rates, double level);

// MG-3466: the reversed form of a motif (each note starts where its mirror ended); notes with one new start keep the
// prime order. Pure.
std::vector<Note> albumMotifRetrograde(const std::vector<Note>& motif);

}  // namespace mg::analysis
