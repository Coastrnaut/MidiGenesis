#pragma once
// MG-3778 (CAP-0198 AC-5): shorten a song with a preview that keeps the chosen peak section. Qt-free, part of mg_core
// (module `arrange`). Contract: specs/3778-mg-3778-pianoroll-shorten-preview/contracts/shorten.md.
//
// previewShorten removes whole sections (never the peak, never a locked section or one before it) with the MG-1160 section delete on a
// copy of the song until it is at most the target length, and lists what goes: the removed bars of the original song
// (1-based, inclusive, adjacent ranges merged), the removed sections and each track that loses notes (name, role, count;
// a note belongs to the bar it starts in). The input song is never changed. commitShorten refuses a changed song
// (shorten.stale_preview) and otherwise installs exactly the previewed result.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

struct ShortenRequest {
    int targetBars = 1;                  // >= 1
    std::optional<std::size_t> peak;     // index in Composition::sections; empty = defaultPeak
};

struct BarSpan {
    int first = 1, last = 1;  // 1-based, inclusive
    bool operator==(const BarSpan&) const = default;
};

struct RemovedSection {
    std::string label;
    BarSpan bars;
    bool operator==(const RemovedSection&) const = default;
};

struct TrackLoss {
    StableId trackId = 0;
    std::string name;
    std::string role;  // roleName(track.role)
    int notes = 0;
    bool operator==(const TrackLoss&) const = default;
};

struct ShortenPreview {
    std::string baseFingerprint;               // tl::songFingerprint of the input song
    Composition result;
    std::size_t peak = 0;
    std::string peakText;                      // "chorus, bars 17-24"
    std::vector<RemovedSection> removedSections;  // original start order
    std::vector<BarSpan> removedBars;           // ascending, adjacent merged
    std::vector<TrackLoss> trackLosses;         // song track order; only tracks that lose notes
    int barsBefore = 0, barsAfter = 0;
    std::string label() const;                  // undo label: "Shorten to 32 bars"
    std::string text() const;                   // the list shown before anything changes
};

// The larger of the end of the last section and the bar holding the end of the last note; at least 1.
int songLengthBars(const Composition& song);
// Highest energy, the first on a tie; empty without sections.
std::optional<std::size_t> defaultPeak(const Composition& song);

// Errors: shorten.no_sections, shorten.bad_peak, shorten.bad_target, shorten.already_short, shorten.cannot_reach (names
// the shortest length that keeps the peak), and the section.* refusals of the section delete.
Result<ShortenPreview> previewShorten(const Composition& song, const ShortenRequest& request);
// shorten.stale_preview when tl::songFingerprint(song) != expectedFingerprint; otherwise the preview's errors. On any
// error `song` is unchanged; on success it equals previewShorten(song, request)->result.
Status commitShorten(Composition& song, const ShortenRequest& request, const std::string& expectedFingerprint);

}  // namespace mg::arrange
