#pragma once
// MG-1879 (album, researcher: create): hook links between the tracks of an album. A hook is a six-note figure (the
// album fingerprint unit, MG-687: unchanged by transposition and tempo) that its own song states at least twice; figures
// of the bible motifs are held out. Each hook is searched in the other songs by the album motif-map detector (MG-703,
// prime, inverted and retrograde, with its chance baseline). A link is a whole use in another song that the detector
// marks found above chance; it lists both tracks, their bars and the form. Similarity against chance, not a quality
// judgement and not a finding of copying. Contract: specs/1879-mg-1879-album-researcher-create/contracts/album-hook-links.md.
// Qt-free, offline, seeded, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/analysis/diversity.h"
#include "midigenesis/core/json.h"

namespace mg::analysis {

inline constexpr const char* kAlbumHookLinksSchema = "mg.album.hook_links/1";
inline constexpr int kAlbumHooksPerSong = 4;
inline constexpr int kAlbumHookMinStatements = 2;

struct AlbumHookLinkPlace {
    std::string song;   // album track id
    std::string track;  // track name in that song
    int barFirst = 1, barLast = 1;  // 1-based
    std::string form;   // prime | inverted | retrograde (target only; "" for the source)
};

struct AlbumHook {
    std::string song;
    FingerprintUnit figure;
    std::vector<int> pitches;  // the first statement
    int statements = 0;
    bool heldOut = false;      // a bible motif figure: not searched
    AlbumHookLinkPlace first;  // the first statement
};

struct AlbumHookLink {
    int hook = 0;  // index into hooks
    AlbumHookLinkPlace from, to;
    std::optional<double> chanceRate;  // target song
};

struct AlbumHookSong {
    std::string song;
    bool measured = false;
    int hooks = 0;  // searched hooks
};

struct AlbumHookLinkReport {
    std::vector<AlbumHookSong> songs;
    std::vector<AlbumHook> hooks;  // searched and held-out hooks, album order
    int heldOut = 0;
    std::vector<AlbumHookLink> links;
};

AlbumHookLinkReport albumHookLinks(const std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& bible,
                                   const AlbumMotifOptions& options = {});
Json albumHookLinksJson(const AlbumHookLinkReport& r);

}  // namespace mg::analysis
